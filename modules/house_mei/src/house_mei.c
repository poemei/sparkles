#define _POSIX_C_SOURCE 200809L
#include "house_mei.h"
#include "stnlabz_abi/module.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <pthread.h>
#include <time.h>

#define HM_CONFIG "/opt/sparkles/modules/house_mei/house_mei.conf"
typedef struct { char object[37],owner[37]; } kiosk;
typedef struct { char admin[37],role[37]; hm_op op; } policy;
typedef struct {
 int enabled; unsigned timeout;
 char group[37],admins[HM_LIMIT][37],roles[HM_LIMIT][37];
 kiosk kiosks[HM_LIMIT]; policy rules[HM_LIMIT];
 size_t na,nr,nk,np;
} config;
typedef struct { hm_request request; hm_reply reply; struct timespec began; } transaction;
static config cfg;
static transaction tx[HM_LIMIT];
static size_t nt;
static pthread_mutex_t lock=PTHREAD_MUTEX_INITIALIZER;
static const stnlabz_module_host_t *host;
static const char *const ops[]={"membership","roles","member_roles","invite","assign","remove"};
static int uuid(const char *s)
{
 if(!s||strlen(s)!=36||!strcmp(s,"00000000-0000-0000-0000-000000000000"))return 0;
 for(size_t i=0;i<36;i++) {
  if(i==8||i==13||i==18||i==23) {if(s[i]!='-')return 0;}
  else if(!((s[i]>='0'&&s[i]<='9')||(s[i]>='a'&&s[i]<='f')))return 0;
 }
 return 1;
}
/* Human-directed House Mei scope; generic SL discovery is unchanged. */
static const char *const managed_roles[]={
 "c9ba3560-5982-fcbd-8b3b-0b77b5066525",
 "14501a6d-dd54-b704-aeda-66482de5be8c",
 "f84ba861-e373-3af6-5d8d-5f0f491183dd"
};
static int managed_role(const char *id)
{
 for(size_t i=0;i<sizeof managed_roles/sizeof managed_roles[0];i++)
  if(!strcmp(id,managed_roles[i]))return 1;
 return 0;
}
/* The existing SL service emits one name: UUID line per verified role.
 * Match UUID suffixes, not mutable display names. Reject malformed lists. */
static int filter_roles(const char *input,char *output,size_t capacity)
{
 size_t used=0;unsigned seen=0;
 if(!input||!output||!capacity)return 0;
 output[0]=0;
 if(!strcmp(input,"No roles returned."))return 1;
 while(*input){
  const char *end=strchr(input,'\n');
  size_t n=end?(size_t)(end-input):strlen(input);
  char id[37];
  if(n<38||input[n-38]!=':'||input[n-37]!=' ')return 0;
  memcpy(id,input+n-36,36);id[36]=0;
  if(!uuid(id)&&strcmp(id,"00000000-0000-0000-0000-000000000000"))return 0;
  for(size_t i=0;i<sizeof managed_roles/sizeof managed_roles[0];i++){
   if(strcmp(id,managed_roles[i]))continue;
   if(seen&(1U<<i))return 0;
   seen|=1U<<i;
   if(n+(used?1U:0U)>=capacity-used)return 0;
   if(used)output[used++]='\n';
   memcpy(output+used,input,n);used+=n;output[used]=0;
  }
  if(!end)break;
  input=end+1;
 }
 return 1;
}
static int contains(char a[][37],size_t n,const char *s)
{ for(size_t i=0;i<n;i++)if(!strcmp(a[i],s))return 1;return 0; }
static int op_parse(const char *s,hm_op *op)
{for(size_t i=0;i<6;i++)if(!strcmp(s,ops[i])){*op=(hm_op)i;return 1;}return 0;}
static int config_read(FILE *f,config *out)
{
 char line[256]; config c={0}; int en=0,to=0;
 c.timeout=30;
 while(fgets(line,sizeof line,f)){
  char *v,*a,*b; size_t n=strlen(line);
  if(n==sizeof line-1&&line[n-1]!='\n')return 0;
  line[strcspn(line,"\r\n")]=0;
  if(!line[0]||line[0]=='#')continue;
  v=strchr(line,'=');if(!v)return 0;*v++=0;
  if(!strcmp(line,"enabled")){if(en++|| (strcmp(v,"0")&&strcmp(v,"1")))return 0;c.enabled=*v=='1';}
  else if(!strcmp(line,"timeout_seconds")){
   char *end; unsigned long x=strtoul(v,&end,10);
   if(to++||!*v||*end||x<1||x>300)return 0;
   c.timeout=(unsigned)x;
  }else if(!strcmp(line,"group")){
   if(c.group[0]||!uuid(v))return 0;
   strcpy(c.group,v);
  }else if(!strcmp(line,"admin")){
   if(!uuid(v)||c.na==HM_LIMIT||contains(c.admins,c.na,v))return 0;
   strcpy(c.admins[c.na++],v);
  }else if(!strcmp(line,"role")){
   if(!uuid(v)||!managed_role(v)||c.nr==HM_LIMIT||contains(c.roles,c.nr,v))return 0;
   strcpy(c.roles[c.nr++],v);
  }else if(!strcmp(line,"kiosk")){
   a=strchr(v,',');if(!a)return 0;*a++=0;
   if(!uuid(v)||!uuid(a)||c.nk==HM_LIMIT)return 0;
   for(size_t i=0;i<c.nk;i++)if(!strcmp(c.kiosks[i].object,v))return 0;
   strcpy(c.kiosks[c.nk].object,v);strcpy(c.kiosks[c.nk++].owner,a);
  }else if(!strcmp(line,"allow")){
   a=strchr(v,',');if(!a)return 0;*a++=0;
   b=strchr(a,',');if(!b)return 0;*b++=0;
   if(!uuid(v)||c.np==HM_LIMIT||!op_parse(a,&c.rules[c.np].op))return 0;
   if(c.rules[c.np].op==HM_ASSIGN||c.rules[c.np].op==HM_REMOVE){
    if(!uuid(b)||!managed_role(b))return 0;
   }else if(strcmp(b,"-"))return 0;
   strcpy(c.rules[c.np].admin,v);strcpy(c.rules[c.np++].role,b);
  }else return 0;
 }
 if(ferror(f))return 0;
 for(size_t i=0;i<c.np;i++)
  if(!contains(c.admins,c.na,c.rules[i].admin)||
     (strcmp(c.rules[i].role,"-")&&!contains(c.roles,c.nr,c.rules[i].role)))return 0;
 *out=c;return 1;
}
static int authorized(config *c,const hm_request *r)
{
 if(!c->enabled||!uuid(c->group)||r->operation<HM_MEMBERSHIP||r->operation>HM_REMOVE||
    !uuid(r->object)||!uuid(r->owner)||!uuid(r->actor)||!uuid(r->target)||
    strcmp(r->actor,r->owner)||!contains(c->admins,c->na,r->actor))return 0;
 size_t i;for(i=0;i<c->nk;i++)if(!strcmp(c->kiosks[i].object,r->object)&&!strcmp(c->kiosks[i].owner,r->owner))break;
 if(i==c->nk)return 0;
 if(r->operation==HM_ASSIGN||r->operation==HM_REMOVE){
  if(!uuid(r->role)||!managed_role(r->role)||!contains(c->roles,c->nr,r->role))return 0;
 }else if(strcmp(r->role,"-"))return 0;
 for(i=0;i<c->np;i++)if(c->rules[i].op==r->operation&&
  !strcmp(c->rules[i].admin,r->actor)&&!strcmp(c->rules[i].role,r->role))return 1;
 return 0;
}
static void result(hm_reply *r,hm_state state,const char *detail)
{r->state=state;snprintf(r->detail,sizeof r->detail,"%s",detail);}
static int valid_id(const char *id)
{size_t n=strlen(id);if(!n||n>64)return 0;for(size_t i=0;i<n;i++)if(!isalnum((unsigned char)id[i])&&id[i]!='-'&&id[i]!='_')return 0;return 1;}
/* Administrative execution remains fail closed until SL exports the required services. */
static void evaluate_verified(const hm_request *r,hm_reply *out)
{
 result(out,HM_RECEIVED,"request received");
 if(!valid_id(r->id)||!authorized(&cfg,r)){
  result(out,HM_FAILED,"authorization denied");return;
 }
 for(size_t i=0;i<nt;i++)if(!strcmp(tx[i].request.id,r->id)&&
  !strcmp(tx[i].request.object,r->object)){
  result(out,HM_FAILED,"duplicate request");return;
 }
 if(nt==HM_LIMIT){result(out,HM_FAILED,"transaction ledger full");return;}
 transaction *t=&tx[nt++];t->request=*r;
 result(&t->reply,HM_AUTHORIZED,"authorized");
 if(clock_gettime(CLOCK_MONOTONIC,&t->began)!=0)
  result(&t->reply,HM_FAILED,"clock unavailable");
 else if(r->operation==HM_MEMBERSHIP && host){
  struct { char group[37],target[37]; unsigned timeout; } query={0};
  struct { int membership; } response={0};
  size_t used=0;
  strcpy(query.group,cfg.group);strcpy(query.target,r->target);
  query.timeout=cfg.timeout>60U?60U:cfg.timeout;
  result(&t->reply,HM_PENDING,"membership lookup pending");
  stnlabz_module_result_t rc=host->invoke_service("sparkles.sl.group.membership",&query,sizeof query,&response,sizeof response,&used);
  if(rc!=STNLABZ_MODULE_OK||used!=sizeof response)
   result(&t->reply,HM_UNVERIFIED,"membership service unavailable or unauthorized");
  else if(response.membership==1)result(&t->reply,HM_VERIFIED,"Verified member");
  else if(response.membership==0)result(&t->reply,HM_VERIFIED,"Verified nonmember");
  else if(response.membership==-2)result(&t->reply,HM_TIMEOUT,"Membership lookup timed out; outcome unverified");
  else result(&t->reply,HM_UNVERIFIED,"Membership response unavailable or incomplete");
 }else if(r->operation==HM_ROLES&&host){
  struct {char group[37];unsigned timeout;} query={0};
  struct {int status;char text[5000];} response={0};
  size_t used=0;strcpy(query.group,cfg.group);query.timeout=cfg.timeout>60U?60U:cfg.timeout;
  result(&t->reply,HM_PENDING,"role discovery pending");
  stnlabz_module_result_t rc=host->invoke_service("sparkles.sl.group.roles",&query,sizeof query,&response,sizeof response,&used);
  if(rc!=STNLABZ_MODULE_OK||used!=sizeof response)
   result(&t->reply,HM_UNVERIFIED,"role discovery service unavailable");
  else if(response.status==1&&memchr(response.text,0,sizeof response.text)&&response.text[0]){
   char filtered[5000];
   if(!filter_roles(response.text,filtered,sizeof filtered))
    result(&t->reply,HM_UNVERIFIED,"Invalid role list; scope could not be verified");
   else result(&t->reply,HM_VERIFIED,filtered[0]?filtered:"No managed House Mei roles returned.");
  }
  else if(response.status==-2)result(&t->reply,HM_TIMEOUT,"Role discovery timed out; outcome unverified");
  else if(response.status==-3)result(&t->reply,HM_UNVERIFIED,"Verified role list exceeds internal output capacity");
  else result(&t->reply,HM_UNVERIFIED,"Simulator role reply invalid or unavailable; see SL role diagnostics");
 }else result(&t->reply,HM_UNVERIFIED,"SL executive service unavailable; no request submitted");
 *out=t->reply;
 fprintf(stderr,"[HOUSE_MEI] operation=%s state=%d request=%s\n",ops[r->operation],out->state,r->id);
}
/* ABI 1.5 application ingress from the SL transport. No mutations or
 * authoritative reads are exposed until generic administrative services exist.
 * UUIDs in the body are targets, not authenticated identities. */
typedef struct {
 char object[37],owner[37],id[65],operation[65],body[511];
} sl_application_request_t;
typedef struct { char text[5000]; } sl_application_reply_t;
/* Public enrollment only from a configured administrator-owned kiosk.
 * The touch target is asserted by that trusted script, not by simulator IM
 * metadata. No public role mutations are enabled by this increment. */
static void public_touch(const sl_application_request_t *in,sl_application_reply_t *out)
{
 struct {char group[37],target[37];unsigned timeout;} query={0};
 struct {char target[37],text[400];} notification={0};
 static struct {char target[37];time_t when;} recent[64];
 static size_t next_recent;
 size_t used=0;int answer=-1,queued=0;time_t now=time(NULL);
 const char *denial=NULL;
 if(!cfg.enabled)denial="module disabled or configuration rejected";
 else if(!host)denial="host unavailable";
 else if(!uuid(cfg.group))denial="group UUID missing or invalid";
 else if(!uuid(in->owner))denial="invalid simulator owner UUID";
 else if(!uuid(in->object))denial="invalid simulator object UUID";
 else if(!uuid(in->body))denial="invalid visitor UUID";
 else if(!valid_id(in->id))denial="invalid request ID";
 else if(!contains(cfg.admins,cfg.na,in->owner))denial="owner not configured as admin";
 size_t i;
 if(!denial){
  for(i=0;i<cfg.nk;i++)if(!strcmp(cfg.kiosks[i].object,in->object)&&!strcmp(cfg.kiosks[i].owner,in->owner))break;
  if(i==cfg.nk)denial="object/owner pair not configured";
 }
 if(denial){
  snprintf(out->text,sizeof out->text,"Public kiosk denied: %s. Object=%s Owner=%s",denial,in->object,in->owner);
  fprintf(stderr,"[HOUSE_MEI] public kiosk denied: %s object=%s owner=%s\n",denial,in->object,in->owner);
  return;
 }
 for(i=0;i<64;i++)if(!strcmp(recent[i].target,in->body)&&now>=recent[i].when&&now-recent[i].when<20){
  snprintf(out->text,sizeof out->text,"Duplicate touch suppressed; try again in 20 seconds");return;
 }
 strcpy(recent[next_recent].target,in->body);recent[next_recent].when=now;next_recent=(next_recent+1)%64;
 strcpy(query.group,cfg.group);strcpy(query.target,in->body);query.timeout=60U; /* allow one bounded capability retry */
 strcpy(notification.target,in->body);
 stnlabz_module_result_t rc=host->invoke_service("sparkles.sl.group.invite",&query,sizeof query,&answer,sizeof answer,&used);
 if(rc!=STNLABZ_MODULE_OK||used!=sizeof answer)answer=-1;
 if(answer==2)snprintf(notification.text,sizeof notification.text,"Welcome to House Mei! Your group invitation was queued. Please accept it and touch the kiosk again. Invitation delivery is not yet verified.");
 else if(answer==1)snprintf(notification.text,sizeof notification.text,"Welcome back to House Mei! Your membership is verified. Touch the kiosk with your House Mei group active to choose House, Domme or Subbie. Each tag is managed independently.");
 else if(answer==-2)snprintf(notification.text,sizeof notification.text,"House Mei membership lookup timed out. Please try again.");
 else snprintf(notification.text,sizeof notification.text,"House Mei membership could not be verified. Please contact the administrator.");
 used=0;rc=host->invoke_service("sparkles.sl.application.notify",&notification,sizeof notification,&queued,sizeof queued,&used);
 snprintf(out->text,sizeof out->text,"Public enrollment: %s; visitor IM %s",answer==2?"invite queued":answer==1?"member verified":answer==-2?"membership timeout":"membership capability failed",rc==STNLABZ_MODULE_OK&&used==sizeof queued&&queued?"queued":"not queued");
}
static void public_tag(const sl_application_request_t *in,sl_application_reply_t *out)
{
 char target[37]={0};const char *comma=strchr(in->body,',');size_t i,used=0;
 struct {char group[37],target[37];unsigned timeout;} membership={0};
 struct {char group[37],target[37],role[37];unsigned timeout,change;} pair={0};
 struct {char target[37],text[400];} note={0};
 struct {int membership;} member={0};int answer=-1,queued=0;
 static char last_ids[64][65];static size_t next_id;
 if(!cfg.enabled||!host||!uuid(cfg.group)||!uuid(in->owner)||!uuid(in->object)||
    !contains(cfg.admins,cfg.na,in->owner)||!valid_id(in->id)||!comma||comma-in->body!=36||
    !managed_role(comma+1))goto denied;
 for(i=0;i<cfg.nk;i++)if(!strcmp(cfg.kiosks[i].object,in->object)&&!strcmp(cfg.kiosks[i].owner,in->owner))break;
 if(i==cfg.nk)goto denied;
 memcpy(target,in->body,36);if(!uuid(target))goto denied;
 for(i=0;i<64;i++)if(!strcmp(last_ids[i],in->id))goto denied;
 strcpy(last_ids[next_id],in->id);next_id=(next_id+1)%64;
 strcpy(membership.group,cfg.group);strcpy(membership.target,target);membership.timeout=60;
 strcpy(note.target,target);
 if(host->invoke_service("sparkles.sl.group.membership",&membership,sizeof membership,&member,sizeof member,&used)!=STNLABZ_MODULE_OK||
    used!=sizeof member||member.membership!=1){
  snprintf(note.text,sizeof note.text,"House Mei membership could not be verified. No tag change submitted.");goto notify;
 }
 strcpy(pair.group,cfg.group);strcpy(pair.target,target);strcpy(pair.role,comma+1);pair.timeout=60;
 pair.change=!strcmp(in->operation,"tag_add")?1:2;
 used=0;
 if(host->invoke_service("sparkles.sl.group.role_pair",&pair,sizeof pair,&answer,sizeof answer,&used)==STNLABZ_MODULE_OK&&
    used==sizeof answer&&answer==(pair.change==1?3:4)){
  const char *name=!strcmp(pair.role,managed_roles[0])?"House":!strcmp(pair.role,managed_roles[1])?"Domme":"Subbie";
  snprintf(note.text,sizeof note.text,"%s tag %s verified. Your other tags were not changed by this request.",name,pair.change==1?"assignment":"removal");
 }else snprintf(note.text,sizeof note.text,"Tag change could not be verified. Check your group roles before retrying.");
notify:
 used=0;
 (void)host->invoke_service("sparkles.sl.application.notify",&note,sizeof note,&queued,sizeof queued,&used);
 snprintf(out->text,sizeof out->text,"%s",note.text);return;
denied:
 snprintf(out->text,sizeof out->text,"Public tag request denied");
}
static stnlabz_module_result_t object_request(const void *input,size_t size,
 void *output,size_t capacity,size_t *used,void *unused)
{
 const sl_application_request_t *in=input;
 sl_application_reply_t *out=output;
 hm_request r={0};hm_reply answer={0};
 const char *comma;
 (void)unused;
 if(used)*used=0;
 if(!in||size!=sizeof *in||!out||capacity<sizeof *out||
    !memchr(in->object,0,sizeof in->object)||!memchr(in->owner,0,sizeof in->owner)||
    !memchr(in->id,0,sizeof in->id)||!memchr(in->operation,0,sizeof in->operation)||
    !memchr(in->body,0,sizeof in->body))return STNLABZ_MODULE_ERR_INVALID_ARGUMENT;
 memset(out,0,sizeof *out);
 if(!strcmp(in->operation,"tag_add")||!strcmp(in->operation,"tag_remove")){
  pthread_mutex_lock(&lock);public_tag(in,out);pthread_mutex_unlock(&lock);
  if(used)*used=sizeof *out;
  return STNLABZ_MODULE_OK;
 }
 if(!strcmp(in->operation,"touch")){
  pthread_mutex_lock(&lock);public_touch(in,out);pthread_mutex_unlock(&lock);
  if(used)*used=sizeof *out;return STNLABZ_MODULE_OK;
 }
 comma=strchr(in->body,',');
 if(!comma||comma-in->body!=36||strlen(comma+1)>=sizeof r.role||
    !op_parse(in->operation,&r.operation)) {
    snprintf(out->text,sizeof out->text,"Malformed administrative request.");
 } else {
    memcpy(r.object,in->object,sizeof r.object);
    memcpy(r.owner,in->owner,sizeof r.owner);
    memcpy(r.actor,in->owner,sizeof r.actor);
    memcpy(r.id,in->id,sizeof r.id);
    memcpy(r.target,in->body,36);
    strcpy(r.role,comma+1);
    pthread_mutex_lock(&lock);
    evaluate_verified(&r,&answer);
    pthread_mutex_unlock(&lock);
    snprintf(out->text,sizeof out->text,"%s",answer.detail);
 }
 if(used)*used=sizeof *out;
 return STNLABZ_MODULE_OK;
}
static stnlabz_module_result_t status(const stnlabz_module_command_t *cmd,
 stnlabz_module_command_reply_fn reply,void *ctx,void *unused)
{
 (void)unused;
 if(!cmd||!reply||!memchr(cmd->arguments,0,sizeof cmd->arguments)||strcmp(cmd->arguments,"status"))
  return STNLABZ_MODULE_ERR_INVALID_ARGUMENT;
 pthread_mutex_lock(&lock);
 int enabled=cfg.enabled;
 pthread_mutex_unlock(&lock);
 return reply(ctx,enabled?"House Mei enabled; membership and role lookup available with compatible SL; mutations unavailable.":"House Mei disabled; no administrative actions permitted.")?STNLABZ_MODULE_OK:STNLABZ_MODULE_ERR_INVALID_STATE;
}
static stnlabz_module_result_t qualify(stnlabz_module_qualification_result_t *q)
{
 if(!q)return STNLABZ_MODULE_ERR_INVALID_ARGUMENT;
 memset(q,0,sizeof *q);
 const char *bad[]={"","x","00000000-0000-0000-0000-000000000000","AAAAAAAA-aaaa-aaaa-aaaa-aaaaaaaaaaaa","11111111-1111-1111-1111-11111111111","111111111111-1111-1111-111111111111","11111111-1111-1111-1111-11111111111z"};
#define CHECK(x) do{q->tests_executed++;if(x)q->tests_passed++;}while(0)
 for(size_t i=0;i<sizeof bad/sizeof bad[0];i++)CHECK(!uuid(bad[i]));
 CHECK(uuid("11111111-1111-1111-1111-111111111111"));
 CHECK(!valid_id("bad id"));CHECK(valid_id("request-1"));
 config c={0};hm_request r={0};CHECK(!authorized(&c,&r));
 hm_op op;CHECK(!op_parse("unknown",&op));CHECK(op_parse("assign",&op)&&op==HM_ASSIGN);
#undef CHECK
 q->tests_failed=q->tests_executed-q->tests_passed;
 q->negative_test_executed=1;q->negative_test_passed=q->tests_failed==0;
 return q->tests_failed?STNLABZ_MODULE_ERR_QUALIFICATION:STNLABZ_MODULE_OK;
}
static stnlabz_module_result_t start(const stnlabz_module_host_t *h)
{
 if(!h||!h->register_command||!h->unregister_command||!h->invoke_service||!h->register_service||!h->unregister_service)return STNLABZ_MODULE_ERR_INVALID_ARGUMENT;
 FILE *f=fopen(HM_CONFIG,"r");config c={0};
 if(f){
  if(!config_read(f,&c)){
   fprintf(stderr,"[HOUSE_MEI] configuration rejected: %s\n",HM_CONFIG);
   memset(&c,0,sizeof c);
  }
  fclose(f);
 }else fprintf(stderr,"[HOUSE_MEI] configuration cannot be opened: %s\n",HM_CONFIG);
 cfg=c;nt=0;memset(tx,0,sizeof tx);
 if(!h->register_command("house_mei",status,NULL))return STNLABZ_MODULE_ERR_START_FAILED;
 if(!h->register_service("sparkles.house_mei.sl.object",object_request,NULL)){
  (void)h->unregister_command("house_mei",NULL);return STNLABZ_MODULE_ERR_START_FAILED;
 }
 host=h;return STNLABZ_MODULE_OK;
}
static stnlabz_module_result_t stop(void)
{
 if(!host||!host->unregister_service("sparkles.house_mei.sl.object",NULL)||!host->unregister_command("house_mei",NULL))return STNLABZ_MODULE_ERR_STOP_FAILED;
 pthread_mutex_lock(&lock);host=NULL;memset(&cfg,0,sizeof cfg);memset(tx,0,sizeof tx);nt=0;pthread_mutex_unlock(&lock);
 return STNLABZ_MODULE_OK;
}
static const stnlabz_module_descriptor_t descriptor={"house_mei","House Mei Administration",0,1,10,STNLABZ_MODULE_API_MAJOR,STNLABZ_MODULE_API_MINOR,qualify,start,stop};
const stnlabz_module_descriptor_t *stnlabz_module_get_descriptor(void){return &descriptor;}
