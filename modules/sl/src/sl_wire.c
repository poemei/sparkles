#include "sl_wire.h"
#include <string.h>

static int hex_digit(unsigned char value)
{
    if (value >= '0' && value <= '9') return (int)(value - '0');
    if (value >= 'a' && value <= 'f') return (int)(value - 'a') + 10;
    if (value >= 'A' && value <= 'F') return (int)(value - 'A') + 10;
    return -1;
}

int sparkles_sl_uuid_parse(const char *text, unsigned char uuid[16])
{
    unsigned int i, digit = 0U;
    unsigned char scratch[16] = {0};
    if (!text || !uuid || strlen(text) != 36U) return 0;
    for (i = 0; i < 36U; ++i) {
        int v;
        if (i == 8U || i == 13U || i == 18U || i == 23U) {
            if (text[i] != '-') return 0;
            continue;
        }
        v = hex_digit((unsigned char)text[i]);
        if (v < 0) return 0;
        if ((digit & 1U) == 0U)
            scratch[digit / 2U] = (unsigned char)(v << 4);
        else
            scratch[digit / 2U] |= (unsigned char)v;
        ++digit;
    }
    memcpy(uuid, scratch, sizeof scratch);
    return 1;
}

void sparkles_sl_uuid_format(const unsigned char uuid[16], char output[37])
{
    static const char hex[] = "0123456789abcdef";
    unsigned int i, j = 0U;
    if (!uuid || !output) return;
    for (i = 0U; i < 16U; ++i) {
        if (i == 4U || i == 6U || i == 8U || i == 10U) output[j++] = '-';
        output[j++] = hex[(uuid[i] >> 4) & 15U];
        output[j++] = hex[uuid[i] & 15U];
    }
    output[j] = '\0';
}

static void put_u32be(unsigned char *dst, uint32_t value)
{
    dst[0] = (unsigned char)(value >> 24);
    dst[1] = (unsigned char)(value >> 16);
    dst[2] = (unsigned char)(value >> 8);
    dst[3] = (unsigned char)value;
}
static void put_u32le(unsigned char *dst, uint32_t value)
{
    dst[0] = (unsigned char)value;
    dst[1] = (unsigned char)(value >> 8);
    dst[2] = (unsigned char)(value >> 16);
    dst[3] = (unsigned char)(value >> 24);
}
static int write_handshake(const sparkles_sl_session_t *session,
                           uint32_t sequence, int movement,
                           unsigned char *out, size_t capacity,
                           size_t *used)
{
    if (used) *used = 0U;
    if (!session || !out || !used || capacity < 46U || sequence == 0U)
        return 0;
    memset(out, 0, 46U);
    out[0] = SPARKLES_SL_FLAG_RELIABLE;
    put_u32be(out + 1U, sequence);
    /* out[5] is extra header byte count. Low-frequency message prefix. */
    out[6] = 0xffU;
    out[7] = 0xffU;
    out[8] = 0x00U;
    out[9] = movement ? 0xf9U : 0x03U;
    if (!movement) {
        put_u32le(out + 10U, session->circuit);
        memcpy(out + 14U, session->session, 16U);
        memcpy(out + 30U, session->agent, 16U);
    } else {
        memcpy(out + 10U, session->agent, 16U);
        memcpy(out + 26U, session->session, 16U);
        put_u32le(out + 42U, session->circuit);
    }
    *used = 46U;
    return 1;
}
int sparkles_sl_use_circuit(const sparkles_sl_session_t *session,
                            uint32_t sequence, unsigned char *out,
                            size_t capacity, size_t *used)
{
    return write_handshake(session, sequence, 0, out, capacity, used);
}
int sparkles_sl_complete_movement(const sparkles_sl_session_t *session,
                                  uint32_t sequence, unsigned char *out,
                                  size_t capacity, size_t *used)
{
    return write_handshake(session, sequence, 1, out, capacity, used);
}

/* Zero coding covers the protocol body (message ID and payload) only,
 * not the first six bytes of the UDP header. Input is not trusted. */
int sparkles_sl_packet_view(const unsigned char *packet, size_t length,
                            unsigned char *decoded, size_t capacity,
                            sparkles_sl_packet_view_t *view)
{
    size_t src, dst, offset, end, message_start;
    unsigned char flags, frequency;
    if (!packet || !decoded || !view || length < 7U || capacity < 7U ||
        length > SPARKLES_SL_PACKET_MAX || capacity > SPARKLES_SL_PACKET_MAX)
        return 0;
    memset(view, 0, sizeof *view);
    flags = packet[0];
    offset = 6U + (size_t)packet[5];
    if (offset >= length || offset > capacity) return 0;
    /* Sequence can be accompanied by trailing ACK records. Strip them
     * before zerocode expansion or message decoding. */
    end = length;
    if (flags & 0x10U) {
        unsigned int ack_count;
        if (end < 8U) return 0;
        ack_count = packet[end - 1U];
        if (ack_count == 0U || (size_t)ack_count > (end - offset - 1U) / 4U)
            return 0;
        end -= 1U + (size_t)ack_count * 4U;
        if (end <= offset) return 0;
    }
    memcpy(decoded, packet, offset);
    dst = offset;
    for (src = offset; src < end; ++src) {
        if ((flags & SPARKLES_SL_FLAG_ZEROCODED) && packet[src] == 0U) {
            unsigned int count;
            if (++src >= end) return 0;
            count = packet[src];
            if (!count || count > capacity - dst) return 0;
            memset(decoded + dst, 0, count);
            dst += count;
        } else {
            if (dst >= capacity) return 0;
            decoded[dst++] = packet[src];
        }
    }
    message_start = offset;
    if (decoded[message_start] != 0xffU) {
        frequency = 0U;
        view->message_id = decoded[message_start++];
    } else {
        if (dst - message_start < 2U) return 0;
        if (decoded[message_start + 1U] != 0xffU) {
            frequency = 1U;
            view->message_id = decoded[message_start + 1U];
            message_start += 2U;
        } else {
            if (dst - message_start < 4U) return 0;
            frequency = 2U;
            view->message_id = (uint32_t)decoded[message_start + 2U] << 8U |
                               (uint32_t)decoded[message_start + 3U];
            message_start += 4U;
        }
    }
    view->flags = flags;
    view->sequence = ((uint32_t)packet[1] << 24U) |
                     ((uint32_t)packet[2] << 16U) |
                     ((uint32_t)packet[3] << 8U) | packet[4];
    view->message_frequency = frequency;
    view->payload = decoded + message_start;
    view->payload_size = dst - message_start;
    return 1;
}

int sparkles_sl_roles_request(const sparkles_sl_session_t *s,const unsigned char group[16],
 const unsigned char request[16],uint32_t seq,unsigned char *out,size_t cap,size_t *used)
{
 if(used)*used=0;
 if(!s||!group||!request||!out||!used||cap<74U||!seq)return 0;
 memset(out,0,74U);out[0]=SPARKLES_SL_FLAG_RELIABLE;put_u32be(out+1,seq);
 out[6]=out[7]=255;out[8]=1;out[9]=115;
 memcpy(out+10,s->agent,16);memcpy(out+26,s->session,16);
 memcpy(out+42,group,16);memcpy(out+58,request,16);*used=74;return 1;
}
static uint32_t roles_u32(const unsigned char *p)
{return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
int sparkles_sl_roles_reply(sparkles_sl_roles_t *state,const unsigned char agent[16],
 const unsigned char *p,size_t n)
{
 if(!state||!agent||!p||n<48U||memcmp(p,agent,16)||memcmp(p+16,state->group,16)||
    memcmp(p+32,state->request,16))return 0;
 if(n<53U)return -1;
 sparkles_sl_roles_t next=*state;
 unsigned int expected=roles_u32(p+48),blocks=p[52];size_t pos=53;
 if(expected>SL_ROLE_MAX||(next.initialized&&next.expected!=expected))return -1;
 next.expected=expected;next.initialized=1;
 for(unsigned int i=0;i<blocks;i++){
  unsigned char id[16];char name[256]={0};
  if(n-pos<16)return -1;
  memcpy(id,p+pos,16);pos+=16;
  for(unsigned int j=0;j<3;j++){
   if(pos>=n)return -1;
   size_t len=p[pos++];
   if(len>n-pos)return -1;
   /* Variable 1 fields are length-delimited. Viewer string reader
    * accepts both terminated and unterminated data. */
   if(j==0&&len){
    size_t chars=len;
    if(p[pos+chars-1]==0)--chars;
    if(memchr(p+pos,0,chars))return -1;
    for(size_t k=0;k<chars;k++)if(p[pos+k]<32||p[pos+k]==127)return -1;
    memcpy(name,p+pos,chars);
   }
   pos+=len;
  }
  if(n-pos<12)return -1;
  pos+=12;
  unsigned int k;
  for(k=0;k<next.count;k++)if(!memcmp(next.ids[k],id,16))break;
  if(k==next.count){
   if(k>=expected)return -1;
   memcpy(next.ids[k],id,16);memcpy(next.names[k],name,sizeof name);next.count++;
  }else if(strcmp(next.names[k],name))return -1;
 }
 if(pos!=n)return -1;
 *state=next;return next.count==next.expected?2:1;
}

int sparkles_sl_role_change(const sparkles_sl_session_t *s,const unsigned char *group,
 const unsigned char *role,const unsigned char *target,unsigned int change,uint32_t seq,
 unsigned char *out,size_t cap,size_t *used)
{
 if(used)*used=0;
 if(!s||!group||!role||!target||!out||!used||cap<95||!seq||(change!=1&&change!=2))return 0;
 memset(out,0,95);out[0]=SPARKLES_SL_FLAG_RELIABLE;put_u32be(out+1,seq);
 out[6]=out[7]=255;out[8]=1;out[9]=86;
 memcpy(out+10,s->agent,16);memcpy(out+26,s->session,16);memcpy(out+42,group,16);
 out[58]=1;memcpy(out+59,role,16);memcpy(out+75,target,16);put_u32le(out+91,change);
 *used=95;return 1;
}
