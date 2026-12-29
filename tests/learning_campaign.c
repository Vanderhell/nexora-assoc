/* SPDX-License-Identifier: LicenseRef-NEXORA-Evaluation-1.0 */
#define _POSIX_C_SOURCE 200809L
#include "combinatorial_memory.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <math.h>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
static uint64_t now_ns(void){static LARGE_INTEGER f;LARGE_INTEGER t;if(!f.QuadPart)QueryPerformanceFrequency(&f);QueryPerformanceCounter(&t);return(uint64_t)(t.QuadPart/f.QuadPart)*1000000000ull+(uint64_t)(t.QuadPart%f.QuadPart)*1000000000ull/(uint64_t)f.QuadPart;}
static const char*timer_name="QueryPerformanceCounter";
#else
static uint64_t now_ns(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return(uint64_t)t.tv_sec*1000000000ull+(uint64_t)t.tv_nsec;}
static const char*timer_name="CLOCK_MONOTONIC";
#endif

#define CLASSES 8u
#define TRAIN_PER_CLASS 2u
#define QUERIES_PER_CLASS 4u
#define TESTS (CLASSES*QUERIES_PER_CLASS)
static const uint32_t seeds[10]={1,7,19,41,97,131,257,1021,65537,0xabcddcba};
static uint32_t rng(uint32_t*x){*x^=*x<<13;*x^=*x>>17;*x^=*x<<5;return*x;}
static void *aligned_mem(size_t n,size_t a,void**raw){uintptr_t p;*raw=malloc(n+a);assert(*raw);p=((uintptr_t)*raw+a-1u)&~(uintptr_t)(a-1u);return(void*)p;}
static void random_center(uint8_t*p,unsigned bits,unsigned active,uint32_t*r){unsigned placed=0;memset(p,0,bits/8);while(placed<active){unsigned k=rng(r)%bits;uint8_t m=(uint8_t)(1u<<(k&7));if(!(p[k/8]&m)){p[k/8]|=m;placed++;}}}
static void noisy(const uint8_t*src,uint8_t*dst,unsigned bits,unsigned rate,uint32_t*r){unsigned k;memcpy(dst,src,bits/8);for(k=0;k<bits;k++)if(rng(r)%10000u<rate*100u)dst[k/8]^=(uint8_t)(1u<<(k&7));}
static unsigned ham(const uint8_t*a,const uint8_t*b,unsigned bytes){unsigned d=0;unsigned i;for(i=0;i<bytes;i++){uint8_t x=(uint8_t)(a[i]^b[i]);while(x){d+=x&1u;x>>=1;}}return d;}
typedef struct{double acc,unknown,false_match;uint64_t ticks;size_t bytes;} score;
static void add_score(score*s,unsigned correct,unsigned unknown,unsigned wrong,unsigned total,uint64_t elapsed,size_t bytes){s->acc+=(double)correct/total;s->unknown+=(double)unknown/total;s->false_match+=(double)wrong/total;s->ticks+=elapsed;s->bytes=bytes;}
static void run_scenario(unsigned bits,unsigned active_pct,unsigned noise_pct,unsigned capacity,uint32_t seed,score out[4]){cm_config cfg;size_t need,al,bytes=bits/8,arena_bytes,train_count=CLASSES*TRAIN_PER_CLASS;void*raw,*arena;cm_context*cm;uint8_t centers[CLASSES][128],training[CLASSES*TRAIN_PER_CLASS][128],query[TESTS][128];uint16_t train_label[CLASSES*TRAIN_PER_CLASS];uint8_t query_label[TESTS];uint32_t state=seed^((uint32_t)bits<<16)^((uint32_t)active_pct<<8)^noise_pct;unsigned cls,j,k,active=(bits*active_pct+50u)/100u,idx=0;size_t entry=bytes+sizeof(uint16_t),slots;uint64_t start;uint8_t*exact,*nearest,*majority;unsigned major_count=0,major_labels[CLASSES];if(active_pct&&active==0)active=1;
 cfg.bits=(uint16_t)bits;cfg.min_active=0;cfg.max_active=(uint16_t)bits;cfg.max_prototypes=(uint16_t)capacity;cfg.merge_radius=0;cfg.recall_radius=(uint16_t)(bits/10u);cfg.support_increment=1;cfg.label_count=CLASSES;assert(cm_memory_requirements(&cfg,&need,&al)==CM_OK);arena=aligned_mem(need,al,&raw);assert(cm_init(&cm,arena,need,&cfg)==CM_OK);arena_bytes=need;
 for(cls=0;cls<CLASSES;cls++){random_center(centers[cls],bits,active,&state);for(j=0;j<TRAIN_PER_CLASS;j++){do{noisy(centers[cls],training[idx],bits,2,&state);}while(!memcmp(centers[cls],training[idx],bytes));train_label[idx]=(uint16_t)cls;idx++;}}
 for(cls=0;cls<CLASSES;cls++)for(j=0;j<QUERIES_PER_CLASS;j++){uint8_t*held=query[cls*QUERIES_PER_CLASS+j];int collision;do{unsigned t;noisy(centers[cls],held,bits,noise_pct,&state);collision=0;for(t=0;t<train_count;t++)if(!memcmp(held,training[t],bytes)){collision=1;break;}}while(collision);query_label[cls*QUERIES_PER_CLASS+j]=(uint8_t)cls;}
 for(j=0;j<TESTS;j++)for(idx=0;idx<train_count;idx++)assert(memcmp(query[j],training[idx],bytes)!=0);
 for(idx=0;idx<train_count;idx++)assert(cm_train(cm,training[idx],bytes,train_label[idx])==CM_OK);
 slots=arena_bytes/entry;if(slots>train_count)slots=train_count;if(slots==0)slots=1;exact=(uint8_t*)calloc(1,arena_bytes);nearest=(uint8_t*)calloc(1,arena_bytes);majority=(uint8_t*)calloc(1,arena_bytes);assert(exact&&nearest&&majority);for(j=0;j<train_count&&j<slots;j++){memcpy(exact+j*entry,training[j],bytes);exact[j*entry+bytes]=(uint8_t)train_label[j];exact[j*entry+bytes+1]=(uint8_t)(train_label[j]>>8);memcpy(nearest+j*entry,training[j],bytes);nearest[j*entry+bytes]=(uint8_t)train_label[j];nearest[j*entry+bytes+1]=(uint8_t)(train_label[j]>>8);}
 /* Majority inference state is one thresholded bitset and label per class, budgeted identically. */
 {unsigned maxclasses=(unsigned)(arena_bytes/entry);if(maxclasses>CLASSES)maxclasses=CLASSES;for(cls=0;cls<maxclasses;cls++){uint16_t ones[1024]={0};uint8_t*dst=majority+major_count*entry;for(j=0;j<train_count;j++)if(train_label[j]==cls)for(k=0;k<bits;k++)ones[k]+=(training[j][k/8]>>(k&7))&1u;for(k=0;k<bits;k++)if((unsigned)ones[k]*2u>=TRAIN_PER_CLASS)dst[k/8]|=(uint8_t)(1u<<(k&7));dst[bytes]=(uint8_t)cls;dst[bytes+1]=0;major_labels[major_count++]=cls;}}
 {unsigned good=0,unk=0,bad=0;start=now_ns();for(j=0;j<TESTS;j++){cm_result r;cm_status st=cm_classify(cm,query[j],bytes,&r);if(st==CM_UNKNOWN)unk++;else if(st==CM_OK){if(r.label==query_label[j])good++;else bad++;}}add_score(&out[0],good,unk,bad,TESTS,now_ns()-start,arena_bytes);}
 {unsigned good=0,unk=0,bad=0;start=now_ns();for(j=0;j<TESTS;j++){int found=-1;for(k=0;k<slots;k++)if(!memcmp(query[j],exact+k*entry,bytes)){found=(int)(exact[k*entry+bytes]|((unsigned)exact[k*entry+bytes+1]<<8));break;}if(found<0)unk++;else if((unsigned)found==query_label[j])good++;else bad++;}add_score(&out[1],good,unk,bad,TESTS,now_ns()-start,arena_bytes);}
 {unsigned good=0,unk=0,bad=0;start=now_ns();for(j=0;j<TESTS;j++){unsigned best=UINT32_MAX,dmin=UINT32_MAX;for(k=0;k<slots;k++){unsigned d=ham(query[j],nearest+k*entry,(unsigned)bytes),label=nearest[k*entry+bytes]|((unsigned)nearest[k*entry+bytes+1]<<8);if(d<dmin||(d==dmin&&label<best)){dmin=d;best=label;}}if(dmin>cfg.recall_radius)unk++;else if(best==query_label[j])good++;else bad++;}add_score(&out[2],good,unk,bad,TESTS,now_ns()-start,arena_bytes);}
 {unsigned good=0,unk=0,bad=0;start=now_ns();for(j=0;j<TESTS;j++){unsigned best=UINT32_MAX,dmin=UINT32_MAX;for(k=0;k<major_count;k++){unsigned d=ham(query[j],majority+k*entry,(unsigned)bytes),label=major_labels[k];if(d<dmin||(d==dmin&&label<best)){dmin=d;best=label;}}if(!major_count||dmin>cfg.recall_radius)unk++;else if(best==query_label[j])good++;else bad++;}add_score(&out[3],good,unk,bad,TESTS,now_ns()-start,arena_bytes);}
 free(exact);free(nearest);free(majority);free(raw);
}
static void emit(unsigned bits,unsigned pct,unsigned noise,unsigned cap){score sum[4]={{0}},per[4];double seed_acc[4][10];unsigned s,m;for(s=0;s<10;s++){memset(per,0,sizeof per);run_scenario(bits,pct,noise,cap,seeds[s],per);for(m=0;m<4;m++){sum[m].acc+=per[m].acc;sum[m].unknown+=per[m].unknown;sum[m].false_match+=per[m].false_match;sum[m].ticks+=per[m].ticks;sum[m].bytes=per[m].bytes;seed_acc[m][s]=per[m].acc;}}printf("%u,%u,%u,%u",bits,pct,noise,cap);for(m=0;m<4;m++){double avg=sum[m].acc/10.0,var=0;for(s=0;s<10;s++){double d=seed_acc[m][s]-avg;var+=d*d;}printf(",%.5f,%.5f,%.5f,%.5f,%.5f,%zu",avg,sqrt(var/10.0),sum[m].unknown/10.0,sum[m].false_match/10.0,(double)sum[m].ticks/10.0,sum[m].bytes);}putchar('\n');}
static void run_adversarial_controls(void){cm_config c={64,0,64,64,0,64,1,4};size_t need,al;void*raw,*arena;cm_context*m;uint8_t a[8]={1},b[8]={2},q[8]={3};cm_result r;cm_statistics st;unsigned i,good=0;uint32_t state=0x31415926u,label_state=0xa5a55a5au;assert(cm_memory_requirements(&c,&need,&al)==CM_OK);arena=aligned_mem(need,al,&raw);assert(cm_init(&m,arena,need,&c)==CM_OK);assert(cm_train(m,a,8,2)==CM_OK&&cm_train(m,b,8,1)==CM_OK);assert(cm_classify(m,q,8,&r)==CM_OK&&r.label==1);assert(cm_train(m,a,8,0)==CM_OK&&cm_train(m,a,8,3)==CM_OK);assert(cm_classify(m,a,8,&r)==CM_OK&&r.label==0);assert(cm_reset(m)==CM_OK);for(i=0;i<100;i++)assert(cm_train(m,a,8,0)==CM_OK);assert(cm_train(m,b,8,1)==CM_OK);assert(cm_classify(m,q,8,&r)==CM_OK&&r.label==0&&r.support==100);free(raw);
 c.max_prototypes=1;assert(cm_memory_requirements(&c,&need,&al)==CM_OK);arena=aligned_mem(need,al,&raw);assert(cm_init(&m,arena,need,&c)==CM_OK);assert(cm_train(m,a,8,0)==CM_OK&&cm_train(m,b,8,1)==CM_OK);assert(cm_stats(m,&st)==CM_OK&&st.replacements==1);assert(cm_classify(m,a,8,&r)==CM_OK&&r.label==1);free(raw);
 c.max_prototypes=32;assert(cm_memory_requirements(&c,&need,&al)==CM_OK);arena=aligned_mem(need,al,&raw);assert(cm_init(&m,arena,need,&c)==CM_OK);for(i=0;i<32;i++){uint8_t p[8];unsigned j;for(j=0;j<8;j++){state^=state<<13;state^=state>>17;state^=state<<5;p[j]=(uint8_t)state;}label_state^=label_state<<13;label_state^=label_state>>17;label_state^=label_state<<5;assert(cm_train(m,p,8,(uint16_t)(label_state%4u))==CM_OK);}for(i=0;i<400;i++){uint8_t p[8];unsigned j;for(j=0;j<8;j++){state^=state<<13;state^=state>>17;state^=state<<5;p[j]=(uint8_t)state;}cm_status s=cm_classify(m,p,8,&r);assert(s==CM_OK);label_state^=label_state<<13;label_state^=label_state>>17;label_state^=label_state<<5;if(r.label==label_state%4u)good++;}fprintf(stderr,"control,random_labels,seed=0x31415926,accuracy=%.5f,queries=400,limit=no_semantic_structure\n",(double)good/400.0);free(raw);}
int main(void){static const unsigned widths[]={64,128,256,512,1024},sparsity[]={0,1,2,5,10,25,50,100},noise[]={0,1,2,5,10,20,40},caps[]={1,8,32,128,512,2048};unsigned w,p,n,c;fprintf(stderr,"timer=%s; seeds=10; heldout_queries_per_seed_scenario=%u; train_noise_pct=2; recall_radius_pct=10\n",timer_name,TESTS);run_adversarial_controls();puts("bits,sparsity_pct,noise_pct,capacity,prototype_acc,prototype_seed_sd,prototype_unknown,prototype_false,prototype_elapsed_ns,prototype_ram,exact_acc,exact_seed_sd,exact_unknown,exact_false,exact_elapsed_ns,exact_ram,nn_acc,nn_seed_sd,nn_unknown,nn_false,nn_elapsed_ns,nn_ram,majority_acc,majority_seed_sd,majority_unknown,majority_false,majority_elapsed_ns,majority_ram");for(w=0;w<5;w++)for(p=0;p<8;p++)for(n=0;n<7;n++)for(c=0;c<6;c++)emit(widths[w],sparsity[p],noise[n],caps[c]);return 0;}
