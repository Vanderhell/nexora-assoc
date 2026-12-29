/* SPDX-License-Identifier: LicenseRef-NEXORA-Evaluation-1.0 */
#include "combinatorial_memory.h"
#include <assert.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

static void test_configs(void){cm_config c={64,0,64,1,0,64,1,2};size_t n,a;assert(cm_memory_requirements(&c,&n,&a)==CM_OK);c.bits=65;assert(cm_memory_requirements(&c,&n,&a)==CM_INVALID_CONFIG);c=(cm_config){64,0,64,1,0,64,1,1};assert(cm_memory_requirements(&c,&n,&a)==CM_INVALID_CONFIG);c=(cm_config){64,0,64,4097,0,64,1,2};assert(cm_memory_requirements(&c,&n,&a)==CM_INVALID_CONFIG);c=(cm_config){64,2,1,1,0,64,1,2};assert(cm_memory_requirements(&c,&n,&a)==CM_INVALID_CONFIG);c=(cm_config){64,0,65,1,0,64,1,2};assert(cm_memory_requirements(&c,&n,&a)==CM_INVALID_CONFIG);c=(cm_config){64,0,64,1,65,64,1,2};assert(cm_memory_requirements(&c,&n,&a)==CM_INVALID_CONFIG);c=(cm_config){64,0,64,1,0,65,1,2};assert(cm_memory_requirements(&c,&n,&a)==CM_INVALID_CONFIG);c=(cm_config){64,0,64,1,0,64,0,2};assert(cm_memory_requirements(&c,&n,&a)==CM_INVALID_CONFIG);c=(cm_config){64,0,64,1,0,64,1,257};assert(cm_memory_requirements(&c,&n,&a)==CM_INVALID_CONFIG);}

static uint32_t seed=0x5eed1234u;
static uint32_t rnd(void){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return seed;}
static void p16(uint8_t*p,uint16_t v){p[0]=(uint8_t)v;p[1]=(uint8_t)(v>>8);}static void p32(uint8_t*p,uint32_t v){p[0]=(uint8_t)v;p[1]=(uint8_t)(v>>8);p[2]=(uint8_t)(v>>16);p[3]=(uint8_t)(v>>24);}static uint32_t crc(const uint8_t*p,size_t n){uint32_t x=0xffffffffu;size_t i;unsigned b;for(i=0;i<n;i++){x^=p[i];for(b=0;b<8;b++)x=(x>>1)^((0u-(x&1u))&0xedb88320u);}return~x;}static void seal(uint8_t*p,size_t n){p32(p+n-4,crc(p,n-4));}
static void *alignmem(size_t n,size_t a,void**raw){uintptr_t p;*raw=malloc(n+a+1);assert(*raw);p=((uintptr_t)*raw+a-1u)&~(uintptr_t)(a-1u);return(void*)p;}
static size_t export_state(cm_context*m,uint8_t*b,size_t cap){size_t n,w;assert(cm_export_size(m,&n)==CM_OK&&n<=cap);assert(cm_export(m,b,cap,&w)==CM_OK&&w==n);return n;}
static void rejects_unchanged(cm_context*m,const uint8_t*bad,size_t n,cm_status expected,const uint8_t*good,size_t gs,uint8_t*before,uint8_t*after,size_t cap){cm_status z;size_t a,b; a=export_state(m,before,cap);z=cm_import(m,bad,n);assert(z==expected);b=export_state(m,after,cap);assert(a==b&&!memcmp(before,after,a));assert(cm_import(m,good,gs)==CM_OK);}
int main(void){test_configs();cm_config c={64,0,64,8,1,16,1,4};size_t need,al,sz,i,w;uint32_t d1,d2,d3;void*raw,*arena,*mis;cm_context*m;uint8_t p[8]={1},q[8]={2},good[1024],bad[1024],before[1024],after[1024],shortbuf[8];cm_result result;cm_candidate candidate[2];assert(cm_memory_requirements(&c,&need,&al)==CM_OK);arena=alignmem(need,al,&raw);assert(cm_init(&m,arena,need,&c)==CM_OK);assert(cm_train(m,p,8,1)==CM_OK&&cm_train(m,q,8,2)==CM_OK);sz=export_state(m,good,sizeof good);assert(sz==86+2*20);
 for(i=0;i<sz;i++)assert(cm_import(m,good,i)==CM_CORRUPT);
 memset(shortbuf,0xa5,sizeof shortbuf);assert(cm_export(m,shortbuf,sizeof shortbuf,&w)==CM_BUFFER_TOO_SMALL&&w==sz);for(i=0;i<sizeof shortbuf;i++)assert(shortbuf[i]==0xa5);assert(cm_import(NULL,good,sz)==CM_INVALID_ARGUMENT);assert(cm_import(m,NULL,sz)==CM_INVALID_ARGUMENT);assert(cm_train(m,p,7,0)==CM_INVALID_ARGUMENT);assert(cm_train(m,p,8,4)==CM_INVALID_ARGUMENT);assert(cm_train(m,NULL,8,0)==CM_INVALID_ARGUMENT);assert(cm_classify(m,p,7,&result)==CM_INVALID_ARGUMENT);assert(cm_classify(m,p,8,NULL)==CM_INVALID_ARGUMENT);candidate[0].label=123;assert(cm_top_k(m,p,8,candidate,0,1,&w)==CM_BUFFER_TOO_SMALL&&w==1&&candidate[0].label==123);assert(cm_distance(NULL,p,8,&d1,&d2,&d3)==CM_INVALID_ARGUMENT);assert(cm_distance(p,q,0,&d1,&d2,&d3)==CM_INVALID_ARGUMENT);if(SIZE_MAX>UINT32_MAX)assert(cm_distance(p,q,(size_t)UINT32_MAX/8u+1u,&d1,&d2,&d3)==CM_OVERFLOW);
 mis=(uint8_t*)arena+1;assert(cm_init(&m,mis,need,&c)==CM_ALIGNMENT);assert(cm_init(&m,arena,need-1,&c)==CM_BUFFER_TOO_SMALL);
 memcpy(bad,good,sz);bad[0]^=1;rejects_unchanged(m,bad,sz,CM_CORRUPT,good,sz,before,after,sizeof before);
 memcpy(bad,good,sz);p16(bad+4,2);seal(bad,sz);rejects_unchanged(m,bad,sz,CM_CORRUPT,good,sz,before,after,sizeof before);
 memcpy(bad,good,sz);p16(bad+6,128);seal(bad,sz);rejects_unchanged(m,bad,sz,CM_INCOMPATIBLE,good,sz,before,after,sizeof before);
 memcpy(bad,good,sz);p32(bad+22,9);seal(bad,sz);rejects_unchanged(m,bad,sz,CM_CORRUPT,good,sz,before,after,sizeof before);
 memcpy(bad,good,sz);p16(bad+82,UINT16_MAX);seal(bad,sz);rejects_unchanged(m,bad,sz,CM_CORRUPT,good,sz,before,after,sizeof before);
 memcpy(bad,good,sz);p16(bad+84,0);seal(bad,sz);rejects_unchanged(m,bad,sz,CM_CORRUPT,good,sz,before,after,sizeof before);
 memcpy(bad,good,sz);memset(bad+86,0,8);seal(bad,sz);rejects_unchanged(m,bad,sz,CM_CORRUPT,good,sz,before,after,sizeof before);
 memcpy(bad,good,sz);memset(bad+86,0xff,8);seal(bad,sz);rejects_unchanged(m,bad,sz,CM_CORRUPT,good,sz,before,after,sizeof before);
 memcpy(bad,good,sz);memcpy(bad+82+20+4,bad+82+4,8);seal(bad,sz);rejects_unchanged(m,bad,sz,CM_CORRUPT,good,sz,before,after,sizeof before);
 memcpy(bad,good,sz);p16(bad+82+20,1);memcpy(bad+82+20+12,bad+82+12,8);seal(bad,sz);rejects_unchanged(m,bad,sz,CM_CORRUPT,good,sz,before,after,sizeof before);
 memcpy(bad,good,sz);p32(bad+34,99);seal(bad,sz);rejects_unchanged(m,bad,sz,CM_CORRUPT,good,sz,before,after,sizeof before);
 for(i=0;i<50000;i++){size_t n=(size_t)(rnd()%(uint32_t)(sz+1));memcpy(bad,good,sz);if(n)bad[rnd()%n]^=(uint8_t)(1u<<(rnd()%8));{cm_status s=cm_import(m,bad,n);if(s!=CM_OK){size_t bn,an;bn=export_state(m,before,sizeof before);an=export_state(m,after,sizeof after);assert(bn==an&&!memcmp(before,after,bn));}else assert(cm_import(m,good,sz)==CM_OK);}}
 for(i=0;i<25000;i++){size_t k,n=(size_t)(rnd()%(uint32_t)(sz+9));for(k=0;k<n;k++)bad[k]=(uint8_t)rnd();{size_t bn=export_state(m,before,sizeof before);cm_status s=cm_import(m,bad,n);if(s!=CM_OK){size_t an=export_state(m,after,sizeof after);assert(bn==an&&!memcmp(before,after,bn));}else assert(cm_import(m,good,sz)==CM_OK);}}
 free(raw);return 0;}
