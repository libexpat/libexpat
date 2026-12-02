/*
 * Copyright (c) 2026 Nikhil Bharti
 * Licensed under the MIT license:
 *
 * Permission is hereby granted, free of charge, to any person obtaining
 * a copy of this software and associated documentation files (the
 * "Software"), to deal in the Software without restriction, including
 * without limitation the rights to use, copy, modify, merge, publish,
 * distribute, sublicense, and/or sell copies of the Software, and to
 * permit persons to whom the Software is furnished to do so, subject to
 * the following conditions:
 *
 * The above copyright notice and this permission notice shall be included
 * in all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,
 * EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF
 * MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.
 * IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY
 * CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT,
 * TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE
 * SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
 */

#include <assert.h>
#include <limits.h>
#include <stdint.h>
#include <string.h>

#include "expat.h"
#include "siphash.h"

#define xstr(s) str(s)
#define str(s) #s

#ifndef ENCODING_FOR_FUZZING
#  error "ENCODING_FOR_FUZZING was not provided to this fuzz target."
#endif

static unsigned char hash_key_1[16] = "FUZZING IS FUN?";
static unsigned char hash_key_2[16] = "FUZZING IS FUN!";

typedef struct {
  XML_Parser parser;
  uint32_t handler_mask;
  uint8_t flags;
  uint8_t abort_on_last;
  int suspends_left;
  int depth;
  const uint8_t *ext_data;
  size_t ext_size;
} FuzzState;

static void
maybe_stop(FuzzState *st, uint32_t bit) {
  if (st == NULL || st->parser == NULL) {
    return;
  }
  if ((st->handler_mask & bit) == 0 || st->suspends_left <= 0) {
    return;
  }
  st->suspends_left--;
  if (st->suspends_left == 0 && st->abort_on_last) {
    XML_StopParser(st->parser, XML_FALSE);
  } else {
    XML_StopParser(st->parser, XML_TRUE);
  }
}

static void XMLCALL
start_element_handler(void *userData, const XML_Char *name,
                      const XML_Char **atts) {
  (void)name;
  (void)atts;
  maybe_stop((FuzzState *)userData, 1u << 0);
}

static void XMLCALL
end_element_handler(void *userData, const XML_Char *name) {
  (void)name;
  maybe_stop((FuzzState *)userData, 1u << 1);
}

static void XMLCALL
char_data_handler(void *userData, const XML_Char *s, int len) {
  (void)s;
  (void)len;
  maybe_stop((FuzzState *)userData, 1u << 2);
}

static void XMLCALL
pi_handler(void *userData, const XML_Char *target, const XML_Char *data) {
  (void)target;
  (void)data;
  maybe_stop((FuzzState *)userData, 1u << 3);
}

static void XMLCALL
comment_handler(void *userData, const XML_Char *data) {
  (void)data;
  maybe_stop((FuzzState *)userData, 1u << 4);
}

static void XMLCALL
start_cdata_handler(void *userData) {
  maybe_stop((FuzzState *)userData, 1u << 5);
}

static void XMLCALL
end_cdata_handler(void *userData) {
  maybe_stop((FuzzState *)userData, 1u << 6);
}

static void XMLCALL
default_handler(void *userData, const XML_Char *s, int len) {
  (void)s;
  (void)len;
  maybe_stop((FuzzState *)userData, 1u << 7);
}

static void XMLCALL
start_doctype_handler(void *userData, const XML_Char *doctypeName,
                      const XML_Char *sysid, const XML_Char *pubid,
                      int has_internal_subset) {
  (void)doctypeName;
  (void)sysid;
  (void)pubid;
  (void)has_internal_subset;
  maybe_stop((FuzzState *)userData, 1u << 8);
}

static void XMLCALL
end_doctype_handler(void *userData) {
  maybe_stop((FuzzState *)userData, 1u << 9);
}

static void XMLCALL
element_decl_handler(void *userData, const XML_Char *name, XML_Content *model) {
  FuzzState *st = (FuzzState *)userData;
  (void)name;
  if (st != NULL && st->parser != NULL && model != NULL) {
    XML_FreeContentModel(st->parser, model);
  }
  maybe_stop(st, 1u << 10);
}

static void XMLCALL
attlist_decl_handler(void *userData, const XML_Char *elname,
                     const XML_Char *attname, const XML_Char *att_type,
                     const XML_Char *dflt, int isrequired) {
  (void)elname;
  (void)attname;
  (void)att_type;
  (void)dflt;
  (void)isrequired;
  maybe_stop((FuzzState *)userData, 1u << 11);
}

static void XMLCALL
xml_decl_handler(void *userData, const XML_Char *version,
                 const XML_Char *encoding, int standalone) {
  (void)version;
  (void)encoding;
  (void)standalone;
  maybe_stop((FuzzState *)userData, 1u << 12);
}

static void XMLCALL
entity_decl_handler(void *userData, const XML_Char *entityName,
                    int is_parameter_entity, const XML_Char *value,
                    int value_length, const XML_Char *base,
                    const XML_Char *systemId, const XML_Char *publicId,
                    const XML_Char *notationName) {
  (void)entityName;
  (void)is_parameter_entity;
  (void)value;
  (void)value_length;
  (void)base;
  (void)systemId;
  (void)publicId;
  (void)notationName;
  maybe_stop((FuzzState *)userData, 1u << 13);
}

static void XMLCALL
unparsed_entity_decl_handler(void *userData, const XML_Char *entityName,
                             const XML_Char *base, const XML_Char *systemId,
                             const XML_Char *publicId,
                             const XML_Char *notationName) {
  (void)entityName;
  (void)base;
  (void)systemId;
  (void)publicId;
  (void)notationName;
  maybe_stop((FuzzState *)userData, 1u << 14);
}

static void XMLCALL
notation_decl_handler(void *userData, const XML_Char *notationName,
                      const XML_Char *base, const XML_Char *systemId,
                      const XML_Char *publicId) {
  (void)notationName;
  (void)base;
  (void)systemId;
  (void)publicId;
  maybe_stop((FuzzState *)userData, 1u << 15);
}

static void XMLCALL
start_ns_handler(void *userData, const XML_Char *prefix, const XML_Char *uri) {
  (void)prefix;
  (void)uri;
  maybe_stop((FuzzState *)userData, 1u << 16);
}

static void XMLCALL
end_ns_handler(void *userData, const XML_Char *prefix) {
  (void)prefix;
  maybe_stop((FuzzState *)userData, 1u << 17);
}

static void XMLCALL
skipped_entity_handler(void *userData, const XML_Char *entityName,
                       int is_parameter_entity) {
  (void)entityName;
  (void)is_parameter_entity;
  maybe_stop((FuzzState *)userData, 1u << 18);
}

static int XMLCALL
not_standalone_handler(void *userData) {
  FuzzState *st = (FuzzState *)userData;
  maybe_stop(st, 1u << 19);
  if (st != NULL && (st->flags & 0x01)) {
    return XML_STATUS_ERROR;
  }
  return XML_STATUS_OK;
}

static int XMLCALL
unknown_encoding_handler(void *encodingHandlerData, const XML_Char *name,
                         XML_Encoding *info) {
  FuzzState *st = (FuzzState *)encodingHandlerData;
  (void)name;
  if (st == NULL || (st->flags & 0x02) || info == NULL) {
    return XML_STATUS_ERROR;
  }
  for (int i = 0; i < 128; i++) {
    info->map[i] = i;
  }
  for (int i = 128; i < 256; i++) {
    info->map[i] = -1;
  }
  info->data = NULL;
  info->convert = NULL;
  info->release = NULL;
  return XML_STATUS_OK;
}

static enum XML_Status
drain_suspended(XML_Parser p) {
  int guard = 32;
  enum XML_Status last_rc = XML_STATUS_OK;
  while (guard-- > 0) {
    XML_ParsingStatus status;
    XML_GetParsingStatus(p, &status);
    if (status.parsing != XML_SUSPENDED) {
      return last_rc;
    }
    last_rc = XML_ResumeParser(p);
    if (last_rc == XML_STATUS_ERROR || last_rc == XML_STATUS_OK) {
      return last_rc;
    }
  }
  XML_ParsingStatus final_status;
  XML_GetParsingStatus(p, &final_status);
  return (final_status.parsing == XML_SUSPENDED) ? XML_STATUS_ERROR : last_rc;
}

static void register_handlers(XML_Parser p, FuzzState *st);

static int XMLCALL
external_entity_ref_handler(XML_Parser parser, const XML_Char *context,
                            const XML_Char *base, const XML_Char *systemId,
                            const XML_Char *publicId) {
  (void)base;
  (void)systemId;
  (void)publicId;
  FuzzState *parent_st = (FuzzState *)XML_GetUserData(parser);
  if (parent_st == NULL || parent_st->depth >= 2) {
    return XML_STATUS_ERROR;
  }

  XML_Parser sub = XML_ExternalEntityParserCreate(parser, context, NULL);
  if (sub == NULL) {
    return XML_STATUS_ERROR;
  }

  FuzzState sub_st = *parent_st;
  sub_st.parser = sub;
  sub_st.depth = parent_st->depth + 1;
  sub_st.suspends_left = (parent_st->flags & 0x04) ? 2 : 0;
  sub_st.abort_on_last = (uint8_t)((parent_st->flags & 0x08) != 0);
  register_handlers(sub, &sub_st);

  const uint8_t *payload = parent_st->ext_data;
  size_t payload_len = parent_st->ext_size;
  if (payload == NULL || payload_len == 0) {
    static const uint8_t fallback[] = "<e/>";
    payload = fallback;
    payload_len = sizeof(fallback) - 1;
  }

  enum XML_Status rc = XML_STATUS_OK;
  size_t off = 0;
  const size_t step = (payload_len > 8) ? (payload_len / 2) : payload_len;
  while (off < payload_len) {
    size_t n = payload_len - off;
    if (n > step) {
      n = step;
    }
    int is_final = (off + n >= payload_len) ? XML_TRUE : XML_FALSE;
    rc = XML_Parse(sub, (const char *)(payload + off), (int)n, is_final);
    if (rc == XML_STATUS_SUSPENDED) {
      rc = drain_suspended(sub);
    }
    if (rc != XML_STATUS_OK) {
      break;
    }
    off += n;
  }

  /* Ensure subparser finished parsing with isFinal == XML_TRUE successfully
   * before returning XML_STATUS_OK, and always free subparser before parent. */
  XML_ParsingStatus sub_status;
  XML_GetParsingStatus(sub, &sub_status);
  int ok = (rc == XML_STATUS_OK && sub_status.parsing == XML_FINISHED);
  XML_ParserFree(sub);
  return ok ? XML_STATUS_OK : XML_STATUS_ERROR;
}

static void
register_handlers(XML_Parser p, FuzzState *st) {
  XML_SetUserData(p, st);
  XML_SetElementHandler(p, start_element_handler, end_element_handler);
  XML_SetCharacterDataHandler(p, char_data_handler);
  XML_SetProcessingInstructionHandler(p, pi_handler);
  XML_SetCommentHandler(p, comment_handler);
  XML_SetCdataSectionHandler(p, start_cdata_handler, end_cdata_handler);
  if (st->flags & 0x10) {
    XML_SetDefaultHandlerExpand(p, default_handler);
  } else {
    XML_SetDefaultHandler(p, default_handler);
  }
  XML_SetDoctypeDeclHandler(p, start_doctype_handler, end_doctype_handler);
  XML_SetElementDeclHandler(p, element_decl_handler);
  XML_SetAttlistDeclHandler(p, attlist_decl_handler);
  XML_SetXmlDeclHandler(p, xml_decl_handler);
  if (st->flags & 0x20) {
    XML_SetUnparsedEntityDeclHandler(p, unparsed_entity_decl_handler);
  } else {
    XML_SetEntityDeclHandler(p, entity_decl_handler);
  }
  XML_SetNotationDeclHandler(p, notation_decl_handler);
  XML_SetNamespaceDeclHandler(p, start_ns_handler, end_ns_handler);
  XML_SetSkippedEntityHandler(p, skipped_entity_handler);
  XML_SetNotStandaloneHandler(p, not_standalone_handler);
  XML_SetUnknownEncodingHandler(p, unknown_encoding_handler, st);
  XML_SetExternalEntityRefHandler(p, external_entity_ref_handler);
}

static void
fuzz_parser(XML_Parser p, const uint8_t *xml_data, size_t xml_size,
            const uint8_t *ext_data, size_t ext_size, uint32_t handler_mask,
            uint8_t ctrl1, uint8_t flags, const uint8_t *raw, size_t raw_size) {
  const uint64_t first = siphash24(raw, raw_size, sip_keyof(hash_key_1));
  const uint64_t second = siphash24(raw, raw_size, sip_keyof(hash_key_2));
  uint8_t entropy[16];
  memcpy(entropy, &first, sizeof(first));
  memcpy(entropy + sizeof(first), &second, sizeof(second));
  XML_SetHashSalt16Bytes(p, entropy);
  (void)sip24_valid;

  FuzzState st;
  st.parser = p;
  st.handler_mask = handler_mask;
  st.flags = flags;
  st.abort_on_last = (uint8_t)((ctrl1 & 0x80) != 0);
  st.suspends_left = 1 + (int)(ctrl1 & 0x07);
  st.depth = 0;
  st.ext_data = ext_data;
  st.ext_size = ext_size;

  register_handlers(p, &st);

  switch ((ctrl1 >> 3) & 0x03) {
  case 0:
    XML_SetParamEntityParsing(p, XML_PARAM_ENTITY_PARSING_NEVER);
    break;
  case 1:
    XML_SetParamEntityParsing(p, XML_PARAM_ENTITY_PARSING_UNLESS_STANDALONE);
    break;
  default:
    XML_SetParamEntityParsing(p, XML_PARAM_ENTITY_PARSING_ALWAYS);
    break;
  }

#ifdef XML_DTD
  XML_SetBillionLaughsAttackProtectionMaximumAmplification(p, 10.0f);
  XML_SetBillionLaughsAttackProtectionActivationThreshold(p, 1024);
#endif
  XML_SetReparseDeferralEnabled(p, (ctrl1 & 0x20) ? XML_TRUE : XML_FALSE);

  const int use_buffer_api = (ctrl1 & 0x40) != 0;
  const size_t chunk_size = 1 + (size_t)((ctrl1 & 0x1F) * 2);

  size_t offset = 0;
  while (offset < xml_size) {
    size_t n = xml_size - offset;
    if (n > chunk_size) {
      n = chunk_size;
    }
    int is_final = (offset + n >= xml_size) ? XML_TRUE : XML_FALSE;
    enum XML_Status rc;
    if (use_buffer_api) {
      void *buf = XML_GetBuffer(p, (int)n);
      if (buf == NULL) {
        break;
      }
      memcpy(buf, xml_data + offset, n);
      rc = XML_ParseBuffer(p, (int)n, is_final);
    } else {
      rc = XML_Parse(p, (const char *)(xml_data + offset), (int)n, is_final);
    }
    if (rc == XML_STATUS_SUSPENDED) {
      rc = drain_suspended(p);
    }
    if (rc == XML_STATUS_ERROR) {
      (void)XML_ErrorString(XML_GetErrorCode(p));
      break;
    }
    offset += n;
  }

  if (xml_size == 0) {
    XML_Parse(p, "", 0, XML_TRUE);
  }
  (void)XML_GetCurrentLineNumber64(p);
}

int
LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
  if (size < 6 || size > 65536) {
    return 0;
  }
  const uint32_t handler_mask = ((uint32_t)data[0]) | ((uint32_t)data[1] << 8)
                                | ((uint32_t)data[2] << 16);
  const uint8_t ctrl1 = data[3];
  const uint8_t flags = data[4];
  const uint8_t split_pct = data[5];

  const uint8_t *body = data + 6;
  const size_t body_size = size - 6;

  /* Split body into main document and optional external-entity payload */
  size_t ext_size = 0;
  if ((flags & 0x40) && body_size >= 4) {
    ext_size = (body_size * (size_t)(split_pct & 0x3F)) / 128;
    if (ext_size > 4096) {
      ext_size = 4096;
    }
  }
  const size_t xml_size = body_size - ext_size;
  const uint8_t *xml_data = body;
  const uint8_t *ext_data = (ext_size > 0) ? (body + xml_size) : NULL;

  XML_Parser p = XML_ParserCreate(xstr(ENCODING_FOR_FUZZING));
  assert(p != NULL);
  fuzz_parser(p, xml_data, xml_size, ext_data, ext_size, handler_mask, ctrl1,
              flags, data, size);

  if (flags & 0x80) {
    if (XML_ParserReset(p, xstr(ENCODING_FOR_FUZZING))) {
      fuzz_parser(p, xml_data, xml_size, ext_data, ext_size,
                  handler_mask ^ 0x55555u, ctrl1, (uint8_t)(flags ^ 0x10), data,
                  size);
    }
  }
  XML_ParserFree(p);

  XML_Parser ns = XML_ParserCreateNS(NULL, '!');
  assert(ns != NULL);
  fuzz_parser(ns, xml_data, xml_size, ext_data, ext_size, handler_mask,
              (uint8_t)(ctrl1 ^ 0x40), flags, data, size);
  XML_ParserFree(ns);
  return 0;
}
