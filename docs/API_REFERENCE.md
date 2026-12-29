<!-- SPDX-License-Identifier: LicenseRef-NEXORA-Evaluation-1.0 -->

# API reference — nexora-assoc

Exact declarations below are reproduced from public headers; headers are canonical. Existing C symbols are retained.

## combinatorial_memory.h

`include/combinatorial_memory.h` is canonical.

```c
#ifndef COMBINATORIAL_MEMORY_H
#define COMBINATORIAL_MEMORY_H
#include <stddef.h>
#include <stdint.h>

typedef struct cm_context cm_context;
typedef enum { CM_OK=0, CM_INVALID_ARGUMENT, CM_INVALID_CONFIG, CM_BUFFER_TOO_SMALL, CM_ALIGNMENT, CM_EMPTY, CM_UNKNOWN, CM_CORRUPT, CM_INCOMPATIBLE, CM_OVERFLOW } cm_status;
typedef struct { uint16_t bits,min_active,max_active,max_prototypes,merge_radius,recall_radius,support_increment; uint16_t label_count; } cm_config;
typedef struct { uint16_t label,support,distance,intersection,union_count; uint64_t recency; const uint8_t *pattern; } cm_candidate;
typedef struct { uint16_t label,distance,intersection,union_count,support; uint8_t within_radius; } cm_result;
typedef struct { uint32_t count; uint64_t train_calls,reinforcements,insertions,replacements,forget_operations,unknown_classifications; } cm_statistics;
size_t cm_context_size(void);
cm_status cm_memory_requirements(const cm_config *,size_t *,size_t *);
cm_status cm_init(cm_context **,void *,size_t,const cm_config *);
cm_status cm_train(cm_context *,const uint8_t *,size_t,uint16_t);
cm_status cm_classify(cm_context *,const uint8_t *,size_t,cm_result *);
cm_status cm_top_k(cm_context *,const uint8_t *,size_t,cm_candidate *,size_t,size_t,size_t *);
cm_status cm_forget_label(cm_context *,uint16_t);
cm_status cm_reset(cm_context *);
cm_status cm_distance(const uint8_t *,const uint8_t *,size_t,uint32_t *,uint32_t *,uint32_t *);
cm_status cm_stats(const cm_context *,cm_statistics *);
cm_status cm_export_size(const cm_context *,size_t *);
cm_status cm_export(const cm_context *,uint8_t *,size_t,size_t *);
cm_status cm_import(cm_context *,const uint8_t *,size_t);
#endif

```
