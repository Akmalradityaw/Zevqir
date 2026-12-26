#ifndef ZEVQIR_LSP_H
#define ZEVQIR_LSP_H

#include "map.h"
#include "value.h"

typedef struct {
    char *uri;
    char *text;
} LspDoc;

int lsp_run(void);
void lsp_send_raw(const char *json);
int lsp_word_at_pos(const char *text, int line0, int col0, char *out, size_t out_sz);

void lsp_send_doc_symbols(const ZValue *id_val, const LspDoc *doc);
void lsp_send_formatting(const ZValue *id_val, const LspDoc *doc);
void lsp_send_rename(const ZValue *id_val, const LspDoc *doc, const ZMap *params);
void lsp_send_semantic_tokens(const ZValue *id_val, const LspDoc *doc);

#endif /* ZEVQIR_LSP_H */
