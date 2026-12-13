#include "../src/house_mei.c"
#include <assert.h>
int main(void)
{
 stnlabz_module_qualification_result_t q;
 assert(qualify(&q)==STNLABZ_MODULE_OK&&q.tests_executed>=10);
 FILE *f=tmpfile();assert(f);
 fputs("enabled=1\ngroup=11111111-1111-1111-1111-111111111111\nadmin=22222222-2222-2222-2222-222222222222\nkiosk=33333333-3333-3333-3333-333333333333,22222222-2222-2222-2222-222222222222\nallow=22222222-2222-2222-2222-222222222222,membership,-\n",f);
 rewind(f);assert(config_read(f,&cfg));fclose(f);
 hm_request r={0};hm_reply out;
 strcpy(r.id,"test-1");strcpy(r.object,"33333333-3333-3333-3333-333333333333");
 strcpy(r.owner,"22222222-2222-2222-2222-222222222222");strcpy(r.actor,r.owner);strcpy(r.target,r.actor);strcpy(r.role,"-");
 assert(authorized(&cfg,&r));evaluate_verified(&r,&out);assert(out.state==HM_UNVERIFIED);
 evaluate_verified(&r,&out);assert(out.state==HM_FAILED);
 r.actor[0]='4';assert(!authorized(&cfg,&r));strcpy(r.actor,r.owner);
 r.operation=HM_INVITE;assert(!authorized(&cfg,&r));
 cfg.enabled=0;assert(!authorized(&cfg,&r));
 {
  char filtered[5000];
  assert(managed_role("c9ba3560-5982-fcbd-8b3b-0b77b5066525"));
  assert(managed_role("14501a6d-dd54-b704-aeda-66482de5be8c"));
  assert(managed_role("f84ba861-e373-3af6-5d8d-5f0f491183dd"));
  assert(!managed_role("8587281b-dfcd-b809-1c5d-8bf3573b31d1"));
  assert(!managed_role("00000000-0000-0000-0000-000000000000"));
  assert(filter_roles("Domme: 14501a6d-dd54-b704-aeda-66482de5be8c\nOwners: 8587281b-dfcd-b809-1c5d-8bf3573b31d1\nHouse: c9ba3560-5982-fcbd-8b3b-0b77b5066525\nsubbbie: f84ba861-e373-3af6-5d8d-5f0f491183dd\nEveryone: 00000000-0000-0000-0000-000000000000",filtered,sizeof filtered));
  assert(!strcmp(filtered,"Domme: 14501a6d-dd54-b704-aeda-66482de5be8c\nHouse: c9ba3560-5982-fcbd-8b3b-0b77b5066525\nsubbbie: f84ba861-e373-3af6-5d8d-5f0f491183dd"));
  assert(!filter_roles("malformed",filtered,sizeof filtered));
  assert(filter_roles("Everyone: 00000000-0000-0000-0000-000000000000",filtered,sizeof filtered)&&!filtered[0]);
  assert(!filter_roles("House: c9ba3560-5982-fcbd-8b3b-0b77b5066525",filtered,10));
  FILE *bad=tmpfile();assert(bad);
  fputs("role=8587281b-dfcd-b809-1c5d-8bf3573b31d1\n",bad);rewind(bad);
  config rejected={0};assert(!config_read(bad,&rejected));fclose(bad);
 }
 puts("House Mei offline policy tests passed");return 0;
}
