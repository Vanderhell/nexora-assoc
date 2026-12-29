/* SPDX-License-Identifier: LicenseRef-NEXORA-Evaluation-1.0 */
#ifndef CM_REFERENCE_MEMORY_H
#define CM_REFERENCE_MEMORY_H
#include "combinatorial_memory.h"
typedef struct cm_ref cm_ref;
cm_ref *cm_ref_create(const cm_config *);
void cm_ref_destroy(cm_ref *);
cm_status cm_ref_train(cm_ref *,const uint8_t *,size_t,uint16_t);
cm_status cm_ref_forget(cm_ref *,uint16_t);
cm_status cm_ref_classify(cm_ref *,const uint8_t *,size_t,cm_result *);
cm_status cm_ref_export(const cm_ref *,uint8_t *,size_t,size_t *);
cm_status cm_ref_stats(const cm_ref *,cm_statistics *);
#endif
