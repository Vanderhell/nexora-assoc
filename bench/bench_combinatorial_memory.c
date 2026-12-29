/* SPDX-License-Identifier: LicenseRef-NEXORA-Evaluation-1.0 */
#define _POSIX_C_SOURCE 200809L
#include "combinatorial_memory.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
static uint64_t now_ns(void){static LARGE_INTEGER f;LARGE_INTEGER t;if(!f.QuadPart)QueryPerformanceFrequency(&f);QueryPerformanceCounter(&t);return (uint64_t)(t.QuadPart/f.QuadPart)*1000000000ull+(uint64_t)(t.QuadPart%f.QuadPart)*1000000000ull/(uint64_t)f.QuadPart;}
static uint64_t resolution_ns(void){LARGE_INTEGER f;QueryPerformanceFrequency(&f);return 1000000000ull/(uint64_t)f.QuadPart;}
static const char*timer_name="QueryPerformanceCounter";
#else
#include <time.h>
static uint64_t now_ns(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return(uint64_t)t.tv_sec*1000000000ull+(uint64_t)t.tv_nsec;}
static uint64_t resolution_ns(void){struct timespec t;clock_getres(CLOCK_MONOTONIC,&t);return(uint64_t)t.tv_sec*1000000000ull+(uint64_t)t.tv_nsec;}
static const char*timer_name="CLOCK_MONOTONIC";
#endif
#define SAMPLES 101u
#define CAPACITY 512u
static uint32_t state=0x4d433034u;
static uint32_t rnd(void){state^=state<<13;state^=state>>17;state^=state<<5;return state;}
static void pattern(uint8_t*p,size_t n){size_t i;memset(p,0,n);for(i=0;i<40;i++){unsigned bit=rnd()%((unsigned)n*8u);p[bit/8]|=(uint8_t)(1u<<(bit&7));}}
static void *aligned_mem(size_t n,size_t a,void**raw){uintptr_t u;*raw=malloc(n+a);if(!*raw)return NULL;u=((uintptr_t)*raw+a-1u)&~(uintptr_t)(a-1u);return(void*)u;}
static uint64_t overhead(void){uint64_t x[SAMPLES],a,b;volatile uint64_t sink=0;unsigned i,j;for(i=0;i<SAMPLES;i++){a=now_ns();for(j=0;j<1000;j++){sink^=now_ns();sink^=now_ns();}b=now_ns();x[i]=(b-a)/1000u;}for(i=0;i<SAMPLES;i++){unsigned k;for(k=i+1;k<SAMPLES;k++)if(x[k]<x[i]){uint64_t t=x[k];x[k]=x[i];x[i]=t;}}printf("timer_pair_calibration_ns=%llu,paired_reads=1000,samples=%u,sink=%llu\n",(unsigned long long)x[SAMPLES/2],SAMPLES,(unsigned long long)sink);return x[SAMPLES/2];}
static void stats(const char*name,uint64_t*v,uint64_t ov){unsigned i;uint64_t med,p95,p99,max;for(i=0;i<SAMPLES;i++){unsigned j;for(j=i+1;j<SAMPLES;j++)if(v[j]<v[i]){uint64_t t=v[j];v[j]=v[i];v[i]=t;}}med=v[SAMPLES/2]>ov?v[SAMPLES/2]-ov:0;p95=v[(SAMPLES*95u)/100u]>ov?v[(SAMPLES*95u)/100u]-ov:0;p99=v[(SAMPLES*99u)/100u]>ov?v[(SAMPLES*99u)/100u]-ov:0;max=v[SAMPLES-1]>ov?v[SAMPLES-1]-ov:0;printf("timing,%s,median_ns=%llu,p95_ns=%llu,p99_ns=%llu,max_ns=%llu,samples=%u,clock_overhead_ns=%llu\n",name,(unsigned long long)med,(unsigned long long)p95,(unsigned long long)p99,(unsigned long long)max,SAMPLES,(unsigned long long)ov);}
static void fill(cm_context*m,uint8_t*p,size_t n,unsigned count){unsigned i;for(i=0;i<count;i++){pattern(p,n);if(cm_train(m,p,n,(uint16_t)(i%16))!=CM_OK){fprintf(stderr,"fill failed at %u\n",i);exit(5);}}}
int main(void){static const unsigned widths[]={64,128,256,512,1024},caps[]={1,8,32,128,512,2048};unsigned wi,ci;cm_config c;size_t req,al;printf("timer=%s,timer_resolution_ns=%llu,compiler=%s,flags=clang_-O2_-std=c11_-Wall_-Wextra_-Werror_-pedantic,seed=0x4d433034\n",timer_name,(unsigned long long)resolution_ns(),__VERSION__);printf("memory,bits,capacity,arena_bytes,context_bytes,pattern_bytes,metadata_and_padding_bytes\n");for(wi=0;wi<5;wi++)for(ci=0;ci<6;ci++){size_t stride=widths[wi]/8;c.bits=(uint16_t)widths[wi];c.min_active=0;c.max_active=c.bits;c.max_prototypes=(uint16_t)caps[ci];c.merge_radius=0;c.recall_radius=c.bits;c.support_increment=1;c.label_count=16;if(cm_memory_requirements(&c,&req,&al)!=CM_OK)return 1;printf("memory,%u,%u,%zu,%zu,%zu,%zu\n",widths[wi],caps[ci],req,cm_context_size(),stride*caps[ci],req-cm_context_size()-stride*caps[ci]);}
 c.bits=1024;c.min_active=0;c.max_active=1024;c.max_prototypes=CAPACITY;c.merge_radius=0;c.recall_radius=1024;c.support_increment=1;c.label_count=16;if(cm_memory_requirements(&c,&req,&al)!=CM_OK)return 2;{void*raw,*arena;cm_context*m;uint8_t p[128],q[128];cm_result result;cm_candidate top[8];uint64_t samples[SAMPLES],ov=overhead();volatile uint64_t sink=0;unsigned i;arena=aligned_mem(req,al,&raw);if(!arena)return 3;if(cm_init(&m,arena,req,&c)!=CM_OK)return 4;fill(m,p,sizeof p,CAPACITY);pattern(q,sizeof q);
 for(i=0;i<SAMPLES;i++){uint64_t a,b;pattern(q,sizeof q);a=now_ns();sink+=(uint64_t)cm_classify(m,q,sizeof q,&result);sink+=result.label;b=now_ns();samples[i]=b-a;}stats("classify_full_capacity",samples,ov);
 for(i=0;i<SAMPLES;i++){uint64_t a,b;size_t written;pattern(q,sizeof q);a=now_ns();sink+=(uint64_t)cm_top_k(m,q,sizeof q,top,8,8,&written);sink+=written;b=now_ns();samples[i]=b-a;}stats("top_k_8_full_capacity",samples,ov);
 for(i=0;i<SAMPLES;i++){uint64_t a,b;cm_reset(m);pattern(q,sizeof q);a=now_ns();sink+=(uint64_t)cm_train(m,q,sizeof q,0);b=now_ns();samples[i]=b-a;}stats("train_insert_empty_arena_scan",samples,ov);
 cm_reset(m);pattern(p,sizeof p);cm_train(m,p,sizeof p,0);for(i=0;i<SAMPLES;i++){uint64_t a,b;a=now_ns();sink+=(uint64_t)cm_train(m,p,sizeof p,0);b=now_ns();samples[i]=b-a;}stats("train_reinforce",samples,ov);
 fill(m,p,sizeof p,CAPACITY);for(i=0;i<SAMPLES;i++){uint64_t a,b;pattern(q,sizeof q);a=now_ns();sink+=(uint64_t)cm_train(m,q,sizeof q,(uint16_t)(i%16));b=now_ns();samples[i]=b-a;}stats("train_replacement_full_capacity",samples,ov);
 for(i=0;i<SAMPLES;i++){uint64_t a,b;cm_reset(m);fill(m,p,sizeof p,CAPACITY);a=now_ns();sink+=(uint64_t)cm_forget_label(m,0);b=now_ns();samples[i]=b-a;}stats("forget_label_full_capacity",samples,ov);printf("sink=%llu\n",(unsigned long long)sink);free(raw);}
 return 0;}
