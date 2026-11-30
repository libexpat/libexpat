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
  uint8_t handler_mask;
  uint8_t abort_on_last;
  int suspends_left;
  int event_count;
} FuzzState;

static void
maybe_stop(FuzzState *st, uint8_t bit) {
  if (st == NULL || st->parser == NULL) {
    return;
  }
  st->event_count++;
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
  maybe_stop((FuzzState *)userData, 0x01);
}

static void XMLCALL
end_element_handler(void *userData, const XML_Char *name) {
  (void)name;
  maybe_stop((FuzzState *)userData, 0x02);
}

static void XMLCALL
char_data_handler(void *userData, const XML_Char *s, int len) {
  (void)s;
  (void)len;
  maybe_stop((FuzzState *)userData, 0x04);
}

static void XMLCALL
start_cdata_handler(void *userData) {
  maybe_stop((FuzzState *)userData, 0x08);
}

static void XMLCALL
end_cdata_handler(void *userData) {
  maybe_stop((FuzzState *)userData, 0x10);
}

static void XMLCALL
comment_handler(void *userData, const XML_Char *data) {
  (void)data;
  maybe_stop((FuzzState *)userData, 0x20);
}

static void XMLCALL
pi_handler(void *userData, const XML_Char *target, const XML_Char *data) {
  (void)target;
  (void)data;
  maybe_stop((FuzzState *)userData, 0x40);
}

static int XMLCALL
external_entity_ref_handler(XML_Parser parser, const XML_Char *context,
                            const XML_Char *base, const XML_Char *systemId,
                            const XML_Char *publicId) {
  (void)base;
  (void)systemId;
  (void)publicId;
  XML_Parser sub = XML_ExternalEntityParserCreate(parser, context, NULL);
  if (sub != NULL) {
    const char mini[] = "<e/>";
    XML_Parse(sub, mini, (int)(sizeof(mini) - 1), XML_TRUE);
    XML_ParserFree(sub);
  }
  return XML_STATUS_OK;
}

static void
drain_suspended(XML_Parser p) {
  int guard = 32;
  while (guard-- > 0) {
    XML_ParsingStatus status;
    XML_GetParsingStatus(p, &status);
    if (status.parsing != XML_SUSPENDED) {
      break;
    }
    enum XML_Status rc = XML_ResumeParser(p);
    if (rc == XML_STATUS_ERROR || rc == XML_STATUS_OK) {
      break;
    }
  }
}

static void
fuzz_parser(XML_Parser p, const uint8_t *xml_data, size_t xml_size,
            uint8_t ctrl0, uint8_t ctrl1, const uint8_t *raw, size_t raw_size) {
  const uint64_t first = siphash24(raw, raw_size, sip_keyof(hash_key_1));
  const uint64_t second = siphash24(raw, raw_size, sip_keyof(hash_key_2));
  uint8_t entropy[16];
  memcpy(entropy, &first, sizeof(first));
  memcpy(entropy + sizeof(first), &second, sizeof(second));
  XML_SetHashSalt16Bytes(p, entropy);
  (void)sip24_valid;

  FuzzState st;
  st.parser = p;
  st.handler_mask = (uint8_t)(ctrl0 | 0x01);
  st.abort_on_last = (uint8_t)((ctrl0 & 0x80) != 0);
  st.suspends_left = 1 + (int)(ctrl1 & 0x07);
  st.event_count = 0;

  XML_SetUserData(p, &st);
  XML_SetElementHandler(p, start_element_handler, end_element_handler);
  XML_SetCharacterDataHandler(p, char_data_handler);
  XML_SetCdataSectionHandler(p, start_cdata_handler, end_cdata_handler);
  XML_SetCommentHandler(p, comment_handler);
  XML_SetProcessingInstructionHandler(p, pi_handler);
  XML_SetExternalEntityRefHandler(p, external_entity_ref_handler);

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
      drain_suspended(p);
    } else if (rc == XML_STATUS_ERROR) {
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
  if (size < 2 || size > 65536) {
    return 0;
  }
  const uint8_t ctrl0 = data[0];
  const uint8_t ctrl1 = data[1];
  const uint8_t *xml_data = data + 2;
  const size_t xml_size = size - 2;

  XML_Parser p = XML_ParserCreate(xstr(ENCODING_FOR_FUZZING));
  assert(p != NULL);
  fuzz_parser(p, xml_data, xml_size, ctrl0, ctrl1, data, size);

  if (ctrl0 & 0x01) {
    if (XML_ParserReset(p, xstr(ENCODING_FOR_FUZZING))) {
      fuzz_parser(p, xml_data, xml_size, (uint8_t)(ctrl0 ^ 0x55), ctrl1, data,
                  size);
    }
  }
  XML_ParserFree(p);

  XML_Parser ns = XML_ParserCreateNS(NULL, '!');
  assert(ns != NULL);
  fuzz_parser(ns, xml_data, xml_size, ctrl0, (uint8_t)(ctrl1 ^ 0x40), data,
              size);
  XML_ParserFree(ns);
  return 0;
}
