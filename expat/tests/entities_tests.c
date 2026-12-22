/* Unit tests related to internal handling of entities
__  __            _
                         ___\ \/ /_ __   __ _| |_
                        / _ \\  /| '_ \ / _` | __|
                       |  __//  \| |_) | (_| | |_
                        \___/_/\_\ .__/ \__,_|\__|
                                 |_| XML parser

   Copyright (c) 2026 Sebastian Pipping <sebastian@pipping.org>
   Copyright (c) 2026 Oswaldo Alejandro Enciso <enciso573@gmail.com>
   Licensed under the MIT license:

   Permission is  hereby granted,  free of charge,  to any  person obtaining
   a  copy  of  this  software   and  associated  documentation  files  (the
   "Software"),  to  deal in  the  Software  without restriction,  including
   without  limitation the  rights  to use,  copy,  modify, merge,  publish,
   distribute, sublicense, and/or sell copies of the Software, and to permit
   persons  to whom  the Software  is  furnished to  do so,  subject to  the
   following conditions:

   The above copyright  notice and this permission notice  shall be included
   in all copies or substantial portions of the Software.

   THE  SOFTWARE  IS  PROVIDED  "AS  IS",  WITHOUT  WARRANTY  OF  ANY  KIND,
   EXPRESS  OR IMPLIED,  INCLUDING  BUT  NOT LIMITED  TO  THE WARRANTIES  OF
   MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN
   NO EVENT SHALL THE AUTHORS OR  COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM,
   DAMAGES OR  OTHER LIABILITY, WHETHER  IN AN  ACTION OF CONTRACT,  TORT OR
   OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE
   USE OR OTHER DEALINGS IN THE SOFTWARE.

   SPDX-License-Identifier: MIT
*/

#include "entities_tests.h"
#include "expat_config.h" // for XML_GE

#if defined(XML_TESTING)
#  include "entities.h" // for isCDataCommentOrPIStart, isPredefinedEntityName, ..
#  include "xmltok.h"   // for XML_TOK_*
#else
#endif

#include "ascii.h"    // for ASCII_*
#include "common.h"   // for g_chunkSize, xcsdup_str
#include "internal.h" // for XmlBigCount
#include "xcs.h"      // for xcslen

#include <stdbool.h> // for bool, false, true
#include <string.h>  // for strlen

static void
assert_entity_expanded_size_equals(XML_Parser parser, const char *text,
                                   XmlBigCount expectedExpandedSize);

static void assert_predefined_entity_name_match(const char *text,
                                                int expectedCharacter);

#if defined(XML_TESTING)
static ENTITY *createGeneralEntityWithText(const char *text);
#endif

START_TEST(test_is_cdata_comment_or_pi_start) {
  // Speed up the test, chunk size expected to not matter in this test
  if (g_chunkSize != 0)
    return;

  XML_Char *const cdataOpen = xcsdup_str("<![CDATA[");
  XML_Char *const commentOpen = xcsdup_str("<!--");
  XML_Char *const piOpen = xcsdup_str("<?");

#if XML_GE == 1 && defined(XML_TESTING) // isCDataCommentOrPIStart is not public
  const size_t expectedCdataOpenLen = xcslen(cdataOpen);
  const size_t expectedCommentOpenLen = xcslen(commentOpen);
  const size_t expectedPiOpenLen = xcslen(piOpen);

  size_t actualCdataOpenLen = 0;
  assert_true(isCDataCommentOrPIStart(cdataOpen, expectedCdataOpenLen,
                                      &actualCdataOpenLen)
              == XML_TOK_CDATA_SECT_OPEN);
  assert_true(actualCdataOpenLen == expectedCdataOpenLen);

  size_t actualCommentOpenLen = 0;
  assert_true(isCDataCommentOrPIStart(commentOpen, expectedCommentOpenLen,
                                      &actualCommentOpenLen)
              == XML_TOK_COMMENT);
  assert_true(actualCommentOpenLen == expectedCommentOpenLen);

  size_t actualPiOpenLen = 0;
  assert_true(
      isCDataCommentOrPIStart(piOpen, expectedPiOpenLen, &actualPiOpenLen)
      == XML_TOK_PI);
  assert_true(actualCdataOpenLen == expectedCdataOpenLen);

  size_t dummy = 0;
  assert_true(isCDataCommentOrPIStart(piOpen, 0, &dummy) == XML_TOK_INVALID);
  assert_true(isCDataCommentOrPIStart(piOpen, 1, &dummy) == XML_TOK_INVALID);
#endif // XML_GE == 1

  free(cdataOpen);
  free(commentOpen);
  free(piOpen);
}
END_TEST

static void
assert_predefined_entity_name_match(const char *text, int expectedCharacter) {
  XML_Char *const xcsText = xcsdup_str(text);
  assert_true(xcsText != NULL);

#if XML_GE == 1 && defined(XML_TESTING) // isPredefinedEntityName is not public
  assert_true(isPredefinedEntityName(xcsText, xcslen(xcsText))
              == expectedCharacter);
#else
  UNUSED_P(expectedCharacter);
#endif // XML_GE == 1

  free(xcsText);
}

START_TEST(test_is_predefined_entity_name) {
  // Speed up the test, chunk size expected to not matter in this test
  if (g_chunkSize != 0)
    return;

  assert_predefined_entity_name_match("amp", ASCII_AMP);
  assert_predefined_entity_name_match("apos", ASCII_APOS);
  assert_predefined_entity_name_match("gt", ASCII_GT);
  assert_predefined_entity_name_match("lt", ASCII_LT);
  assert_predefined_entity_name_match("quot", ASCII_QUOT);
}
END_TEST

#if defined(XML_TESTING)
static ENTITY *
createGeneralEntityWithText(const char *text) {
  assert_true(text != NULL);

  ENTITY *const entity = calloc(1, sizeof(ENTITY));
  assert_true(entity != NULL);

  entity->textPtr = xcsdup_str(text);
  assert_true(entity->textPtr != NULL);

  entity->textLen = xcslen(entity->textPtr);

#  if XML_GE == 1
  entity->scanPtr = entity->textPtr;
#  endif // XML_GE == 1

  return entity;
}
#endif

static void
assert_entity_expanded_size_equals(XML_Parser parser, const char *text,
                                   XmlBigCount expectedExpandedSize) {
#if defined(XML_TESTING) // scanEntityText is not public
  // Turn `text` into a general entity with that text
  ENTITY *const entity = createGeneralEntityWithText(text);

#  if XML_GE == 1
  XmlBigCount actualExpandedSize = 0;
  assert_true(scanEntityText(parser, entity, &entity->scanPtr,
                             &actualExpandedSize, NULL)
              == ENTITY_SCAN_COMPLETE);
  assert_true(entity->scanPtr == entity->textPtr + entity->textLen);
  assert_true(actualExpandedSize == expectedExpandedSize);
#  else
  UNUSED_P(parser);
  UNUSED_P(expectedExpandedSize);
#  endif // XML_GE == 1

  free((XML_Char *)entity->textPtr);
  free(entity);
#else
  UNUSED_P(parser);
  UNUSED_P(text);
  UNUSED_P(expectedExpandedSize);
#endif
}

START_TEST(test_scan_entity_text) {
  // Speed up the test, chunk size expected to not matter in this test
  if (g_chunkSize != 0)
    return;

  const char *const doc = "<!DOCTYPE doc[\n"
                          "  <!ENTITY ten '123456789a'>\n"
                          "]>\n"
                          "<doc/>";
  XML_Parser parser = XML_ParserCreate(NULL);
  assert_true(parser != NULL);
  assert_true(XML_Parse_SINGLE_BYTES(parser, doc, (int)strlen(doc),
                                     /*isFinal=*/XML_TRUE)
              == XML_STATUS_OK);

  assert_entity_expanded_size_equals(parser, "", 0);
  assert_entity_expanded_size_equals(parser, "123", 3);
  assert_entity_expanded_size_equals(parser, "&amp;&apos;&gt;&lt;&quot;",
                                     strlen("&amp;&apos;&gt;&lt;&quot;") + 5);
  assert_entity_expanded_size_equals(parser, "&undefined;",
                                     strlen("&undefined;"));

  // Extract entity "ten" and set its `.expandedSize` so that we can scan text
  // that refers to "&ten;" without blocking
#if XML_GE == 1 && defined(XML_TESTING) // scanEntityText is not public
  ENTITY *entityTen = NULL;
#endif
  {
#if defined(XML_TESTING) // ENTITY and scanEntityText are not public
    ENTITY *const entityReferencingTen
        = createGeneralEntityWithText("referencing &ten;");
    assert_true(entityReferencingTen != NULL);

#  if XML_GE == 1
    assert_true(scanEntityText(parser, entityReferencingTen,
                               &entityReferencingTen->scanPtr,
                               &entityReferencingTen->expandedSize, &entityTen)
                == ENTITY_SCAN_BLOCKED);
    assert_true(entityTen != NULL);
    assert_true(entityReferencingTen->expandedSize == strlen("referencing "));
    assert_true(entityReferencingTen->scanPtr
                == entityReferencingTen->textPtr
                       + entityReferencingTen->expandedSize);
    XML_Char *const ten = xcsdup_str("ten");
    assert_true(xcscmp(entityTen->name, ten) == 0);
    free(ten);

    entityTen->expandedSize = 10; // which makes it stop being a blocker
#  endif                          // XML_GE == 1

    free((XML_Char *)entityReferencingTen->textPtr);
    free(entityReferencingTen);
#endif
  }

  assert_entity_expanded_size_equals(parser, "&ten;",
                                     strlen("&ten;") + strlen("123456789a"));
  assert_entity_expanded_size_equals(
      parser, "[&ten;&ten;|&ten;]",
      3 * (strlen("&ten;") + strlen("123456789a")) + strlen("[|]"));

  // Cases where no entities should be recognized
  assert_entity_expanded_size_equals(
      parser, "<![CDATA[&ten;]]><!--&ten;--><?php &ten;?>",
      strlen("<![CDATA[&ten;]]><!--&ten;--><?php &ten;?>"));
  assert_entity_expanded_size_equals(parser, "<![CDATA[&ten;",
                                     strlen("<![CDATA[&ten;"));
  assert_entity_expanded_size_equals(parser, "<!--&ten;", strlen("<!--&ten;"));
  assert_entity_expanded_size_equals(parser, "<?php &ten;",
                                     strlen("<?php &ten;"));

  XML_ParserFree(parser);
}
END_TEST

#ifdef XML_DTD
typedef struct {
  const char *outerEntContent;
  bool fooSeen;
  bool fooMatches;
} ext_pe_entity_value_data;

static int XMLCALL
ext_pe_entity_value_ref_handler(XML_Parser parser, const XML_Char *context,
                                const XML_Char *base, const XML_Char *systemId,
                                const XML_Char *publicId) {
  UNUSED_P(base);
  UNUSED_P(publicId);
  ext_pe_entity_value_data *const data = XML_GetUserData(parser);
  const char *content = NULL;

  if (systemId && xcscmp(systemId, XCS("ext.dtd")) == 0) {
    content = "<!ENTITY % inner 'hello'>\n"
              "<!ENTITY % outer SYSTEM 'outer.ent'>\n"
              "<!ENTITY foo '%outer; world'>\n"
              "<!ENTITY bar '%inner;'>\n";
  } else if (systemId && xcscmp(systemId, XCS("outer.ent")) == 0) {
    content = data->outerEntContent;
  } else {
    assert_true(0 && "unexpected system ID");
    return XML_STATUS_ERROR;
  }

  XML_Parser sub = XML_ExternalEntityParserCreate(parser, context, NULL);
  if (! sub)
    return XML_STATUS_ERROR;

  enum XML_Status st = XML_Parse64(sub, content, strlen(content), XML_TRUE);
  XML_ParserFree(sub);
  return st;
}

static void XMLCALL
ext_pe_entity_value_decl_handler(void *userData, const XML_Char *entityName,
                                 int is_parameter_entity, const XML_Char *value,
                                 int value_length, const XML_Char *base,
                                 const XML_Char *systemId,
                                 const XML_Char *publicId,
                                 const XML_Char *notationName) {
  UNUSED_P(is_parameter_entity);
  UNUSED_P(base);
  UNUSED_P(systemId);
  UNUSED_P(publicId);
  UNUSED_P(notationName);
  ext_pe_entity_value_data *const data = userData;
  if (value && xcscmp(entityName, XCS("foo")) == 0) {
    data->fooSeen = true;
    const XML_Char *const expected = XCS("hello world");
    data->fooMatches
        = (value_length == (int)xcslen(expected)
           && memcmp(value, expected, (size_t)value_length * sizeof(XML_Char))
                  == 0);
  }
}

static void
run_ext_pe_entity_value_test(const char *outerEntContent) {
  const char *const doc = "<!DOCTYPE doc SYSTEM \"ext.dtd\">\n"
                          "<doc>&foo;</doc>";
  ext_pe_entity_value_data data = {outerEntContent, false, false};

  XML_Parser parser = XML_ParserCreate(NULL);
  assert_true(parser != NULL);
  XML_SetUserData(parser, &data);
  XML_SetParamEntityParsing(parser, XML_PARAM_ENTITY_PARSING_ALWAYS);
  XML_SetExternalEntityRefHandler(parser, ext_pe_entity_value_ref_handler);
  XML_SetEntityDeclHandler(parser, ext_pe_entity_value_decl_handler);

  assert_true(XML_Parse64(parser, doc, strlen(doc), XML_TRUE) == XML_STATUS_OK);
  assert_true(data.fooSeen);
  assert_true(data.fooMatches);

  XML_ParserFree(parser);
}

START_TEST(test_ext_pe_in_entity_value_no_xml_decl) {
  if (g_chunkSize != 0)
    return;
  run_ext_pe_entity_value_test("%inner;");
}
END_TEST

START_TEST(test_ext_pe_in_entity_value_with_xml_decl) {
  if (g_chunkSize != 0)
    return;
  run_ext_pe_entity_value_test("<?xml version=\"1.0\"?>%inner;");
}
END_TEST
#endif /* XML_DTD */

void
make_entities_test_case(Suite *s) {
  TCase *const tc_entities = tcase_create("entities tests");
  suite_add_tcase(s, tc_entities);
  tcase_add_test(tc_entities, test_is_cdata_comment_or_pi_start);
  tcase_add_test(tc_entities, test_is_predefined_entity_name);
  tcase_add_test(tc_entities, test_scan_entity_text);
#ifdef XML_DTD
  tcase_add_test(tc_entities, test_ext_pe_in_entity_value_no_xml_decl);
  tcase_add_test(tc_entities, test_ext_pe_in_entity_value_with_xml_decl);
#endif /* XML_DTD */
}
