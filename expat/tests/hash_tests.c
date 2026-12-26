/* Tests related to the hash tables used inside Expat
__  __            _
                         ___\ \/ /_ __   __ _| |_
                        / _ \\  /| '_ \ / _` | __|
                       |  __//  \| |_) | (_| | |_
                        \___/_/\_\ .__/ \__,_|\__|
                                 |_| XML parser

   Copyright (c) 2026 Sebastian Pipping <sebastian@pipping.org>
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

#include "expat_config.h"

#include "hash_tests.h"

#if defined(XML_TESTING)
#  include "hash_table.h"
#endif

#include "common.h" // for XCS, g_chunkSize, duff_allocator
#include "expat.h"
#include "internal.h" // for UNUSED_P, xmlSetHashSalt
#include "memcheck.h" // for tracking_free, tracking_report
#include "minicheck.h"
#include "../lib/xcs.h" // for xcscmp

#include <stdbool.h>
#include <stdint.h> // for uint8_t
#include <string.h> // for memcmp, strlen

START_TEST(test_hash_table) {
#if defined(XML_TESTING) // because the hash tables are not public API
  // The test is not doing any parsing, so a single run
  // (with `g_chunkSize == 0`) is enough
  if (g_chunkSize != 0)
    return;

  typedef struct {
    const XML_Char *name;
    bool initialized;
  } NAME_AND_FLAG;

  HASH_TABLE table;
  XML_Parser parser = XML_ParserCreate(NULL);
  hashTableInit(&table, parser);

  const XML_Char *const key1 = XCS("key1");
  const XML_Char *const key2 = XCS("key2");
  const XML_Char *const key3 = XCS("key1overlap");

  // Self-test: `key3` starts with `key1` but is different from it
  assert_true(memcmp(key1, key3, keylen(key1)) == 0);
  assert_true(keyeq(key1, keylen(key1), key3) == XML_FALSE);

  // Test: Look up false for all keys because the table is empty
  assert_true(lookup(parser, &table, key1, 0) == NULL);
  assert_true(lookup(parser, &table, key2, 0) == NULL);
  assert_true(lookup(parser, &table, key3, 0) == NULL);

  // Test: Iteration yields 0 items initially
  {
    HASH_TABLE_ITER iter1;
    hashTableIterInit(&iter1, &table);
    assert_true(hashTableIterNext(&iter1) == NULL);
  }

  // Test: Insertion works (including initialization to zero)
  NAME_AND_FLAG *const inserted1
      = (NAME_AND_FLAG *)lookup(parser, &table, key1, sizeof(NAME_AND_FLAG));
  assert_true(inserted1 != NULL);
  assert_true(inserted1->name == key1);
  assert_true(! inserted1->initialized);

  // Make it possible to tell the struct apart from a freshly inserted version
  inserted1->initialized = true;

  // Test: Only present keys can be looked up
  assert_true(lookup(parser, &table, key1, 0) != NULL);
  assert_true(lookup(parser, &table, key2, 0) == NULL);
  assert_true(lookup(parser, &table, key3, 0) == NULL);

  // Test: Key length works without false positives
  assert_true(lookupWithLength(parser, &table, key3, /*nameLen=*/3, 0) == NULL);
  assert_true(lookupWithLength(parser, &table, key3, /*nameLen=*/4, 0) != NULL);
  assert_true(lookupWithLength(parser, &table, key3, /*nameLen=*/5, 0) == NULL);

  // TEST: Lookup does not reset existing entries to zeros
  NAME_AND_FLAG *const found
      = (NAME_AND_FLAG *)lookup(parser, &table, key1, sizeof(NAME_AND_FLAG));
  assert_true(found != NULL);
  assert_true(found->name == key1);
  assert_true(found->initialized); // this is key

  // Test: Insertion of a second item works
  assert_true(lookup(parser, &table, key2, 0) == NULL);
  assert_true(lookup(parser, &table, key2, sizeof(NAME_AND_FLAG)) != NULL);
  assert_true(lookup(parser, &table, key2, 0) != NULL);

  // Test: Iteration yields nothing but the two expected items
  {
    HASH_TABLE_ITER iter2;
    hashTableIterInit(&iter2, &table);
    size_t itemCount = 0;
    while (true) {
      const NAME_AND_FLAG *const item
          = (const NAME_AND_FLAG *)hashTableIterNext(&iter2);
      if (item == NULL)
        break;

      itemCount++;

      if (keyeq(key1, keylen(key1), item->name) == XML_TRUE)
        assert_true(item->initialized);
      else if (keyeq(key2, keylen(key2), item->name) == XML_TRUE)
        assert_true(! item->initialized);
      else
        fail("unexpected item .name");
    }
    assert_true(itemCount == 2);
  }

  // Test: After clearing all lookups fail
  hashTableClear(&table);
  assert_true(lookup(parser, &table, key1, 0) == NULL);
  assert_true(lookup(parser, &table, key2, 0) == NULL);
  assert_true(lookup(parser, &table, key3, 0) == NULL);

  // Test: After clearing iteration yields 0 items again
  {
    HASH_TABLE_ITER iter3;
    hashTableIterInit(&iter3, &table);
    assert_true(hashTableIterNext(&iter3) == NULL);
  }

  hashTableDestroy(&table);
  XML_ParserFree(parser);
#endif
}
END_TEST

/* 16 distinct namespace prefix bindings separated by CONTEXT_SEP (0x0C) so
   that a hash-salt mismatch between setContext() and subsequent parsing is
   effectively guaranteed to trigger a prefix lookup miss. */
static const XML_Char g_sixteenPrefixContext[]
    = XCS("p0=http://e/0\fp1=http://e/1\fp2=http://e/2\fp3=http://e/3\f"
          "p4=http://e/4\fp5=http://e/5\fp6=http://e/6\fp7=http://e/7\f"
          "p8=http://e/8\fp9=http://e/9\fp10=http://e/10\fp11=http://e/11\f"
          "p12=http://e/12\fp13=http://e/13\fp14=http://e/14\fp15=http://e/15");

static const char g_sixteenPrefixEntityDoc[]
    = "<p0:a/><p1:a/><p2:a/><p3:a/><p4:a/><p5:a/><p6:a/><p7:a/>"
      "<p8:a/><p9:a/><p10:a/><p11:a/><p12:a/><p13:a/><p14:a/><p15:a/>";

START_TEST(test_hash_salt_subparser_ns_context_survives_root_start) {
  if (g_chunkSize != 0)
    return;

  XML_Parser root = XML_ParserCreateNS(NULL, (XML_Char)'!');
  assert_true(root != NULL);

  /* Create subparser before root has started parsing and without an explicit
     hash salt: XML_ExternalEntityParserCreate must initialize root's hash salt
     before setContext() populates sub->m_dtd->prefixes. */
  XML_Parser sub
      = XML_ExternalEntityParserCreate(root, g_sixteenPrefixContext, NULL);
  assert_true(sub != NULL);

  /* Starting root must preserve the hash salt already used by sub. */
  assert_true(XML_Parse(root, "<r/>", 4, XML_TRUE) == XML_STATUS_OK);

  /* All 16 prefixes inserted into sub's prefix table must still resolve. */
  assert_true(XML_Parse(sub, g_sixteenPrefixEntityDoc,
                        (int)strlen(g_sixteenPrefixEntityDoc), XML_TRUE)
              == XML_STATUS_OK);

  XML_ParserFree(sub);
  XML_ParserFree(root);
}
END_TEST

START_TEST(test_hash_salt_refused_after_subparser_created) {
  if (g_chunkSize != 0)
    return;

  const uint8_t salt1[16]
      = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16};
  const uint8_t salt2[16]
      = {16, 15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1};

  XML_Parser root = XML_ParserCreateNS(NULL, (XML_Char)'!');
  assert_true(root != NULL);

  /* Before any subparser is created, setting the hash salt works. */
  assert_true(XML_SetHashSalt16Bytes(root, salt1) == XML_TRUE);

  XML_Parser sub
      = XML_ExternalEntityParserCreate(root, g_sixteenPrefixContext, NULL);
  assert_true(sub != NULL);
  XML_Parser grandchild
      = XML_ExternalEntityParserCreate(sub, g_sixteenPrefixContext, NULL);
  assert_true(grandchild != NULL);

  /* Hash salt must now be locked across the entire parser family, even though
     root is still in XML_INITIALIZED state. */
  assert_true(XML_SetHashSalt16Bytes(root, salt2) == XML_FALSE);
  assert_true(XML_SetHashSalt16Bytes(sub, salt2) == XML_FALSE);
  assert_true(XML_SetHashSalt16Bytes(grandchild, salt2) == XML_FALSE);
#if defined(XML_TESTING)
  assert_true(xmlSetHashSalt(root, 0) == 0);
  assert_true(xmlSetHashSalt(root, 123) == 0);
  assert_true(xmlSetHashSalt(sub, 123) == 0);
  assert_true(xmlSetHashSalt(grandchild, 123) == 0);
#endif

  /* Both subparsers must still find all prefixes hashed under salt1. */
  assert_true(XML_Parse(sub, g_sixteenPrefixEntityDoc,
                        (int)strlen(g_sixteenPrefixEntityDoc), XML_TRUE)
              == XML_STATUS_OK);
  assert_true(XML_Parse(grandchild, g_sixteenPrefixEntityDoc,
                        (int)strlen(g_sixteenPrefixEntityDoc), XML_TRUE)
              == XML_STATUS_OK);

  XML_ParserFree(grandchild);
  XML_ParserFree(sub);

  /* Even after freeing all subparsers, root remains locked until reset
     (a subparser may have populated root's shared DTD). */
  assert_true(XML_SetHashSalt16Bytes(root, salt2) == XML_FALSE);
#if defined(XML_TESTING)
  assert_true(xmlSetHashSalt(root, 0) == 0);
  assert_true(xmlSetHashSalt(root, 456) == 0);
#endif

  /* Resetting root clears its DTD and unlocks hash-salt configuration again. */
  assert_true(XML_ParserReset(root, NULL) == XML_TRUE);
  assert_true(XML_SetHashSalt16Bytes(root, salt2) == XML_TRUE);
#if defined(XML_TESTING)
  assert_true(xmlSetHashSalt(root, 0) == 1);
  assert_true(xmlSetHashSalt(root, 456) == 1);
#endif

  XML_ParserFree(root);

  /* A failed XML_ExternalEntityParserCreate (OOM) must not lock the root
     parser's hash salt. */
  const XML_Memory_Handling_Suite memsuite
      = {duff_allocator, duff_reallocator, tracking_free};
  bool sawSubparserOom = false;
  bool sawSubparserCreated = false;
  for (int failAt = 0; failAt < 128; failAt++) {
    g_allocation_count = ALLOC_ALWAYS_SUCCEED;
    g_reallocation_count = REALLOC_ALWAYS_SUCCEED;

    XML_Parser oomRoot = XML_ParserCreate_MM(NULL, &memsuite, XCS("!"));
    assert_true(oomRoot != NULL);

    g_allocation_count = failAt;
    XML_Parser oomSub
        = XML_ExternalEntityParserCreate(oomRoot, g_sixteenPrefixContext, NULL);
    g_allocation_count = ALLOC_ALWAYS_SUCCEED;

    const XML_Bool saltResult = XML_SetHashSalt16Bytes(oomRoot, salt2);
    const bool created = (oomSub != NULL);
    if (created)
      XML_ParserFree(oomSub);
    XML_ParserFree(oomRoot);
    assert_true(tracking_report());

    if (! created) {
      sawSubparserOom = true;
      assert_true(saltResult == XML_TRUE);
    } else {
      sawSubparserCreated = true;
      assert_true(saltResult == XML_FALSE);
      break;
    }
  }
  assert_true(sawSubparserOom);
  assert_true(sawSubparserCreated);
}
END_TEST

#if defined(XML_DTD)
typedef struct {
  int defaultAttrCount;
  int entityCharCount;
} SharedDtdCounts;

static void XMLCALL
count_default_attrs_start_element(void *userData, const XML_Char *name,
                                  const XML_Char **atts) {
  UNUSED_P(name);
  SharedDtdCounts *const counts = (SharedDtdCounts *)userData;
  for (size_t i = 0; atts[i] != NULL; i += 2) {
    if (xcscmp(atts[i], XCS("a")) == 0 && xcscmp(atts[i + 1], XCS("ok")) == 0) {
      counts->defaultAttrCount++;
    }
  }
}

static void XMLCALL
count_entity_char_data(void *userData, const XML_Char *s, int len) {
  SharedDtdCounts *const counts = (SharedDtdCounts *)userData;
  for (int i = 0; i < len; i++) {
    if (s[i] == (XML_Char)'v') {
      counts->entityCharCount++;
    }
  }
}

START_TEST(test_hash_salt_subparser_shared_dtd_survives_root_start) {
  if (g_chunkSize != 0)
    return;

  const uint8_t salt2[16]
      = {16, 15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1};
  const char *const dtdDecl
      = "<!ENTITY e0 'v'><!ELEMENT d0 (#PCDATA)><!ATTLIST d0 a CDATA 'ok'>"
        "<!ENTITY e1 'v'><!ELEMENT d1 (#PCDATA)><!ATTLIST d1 a CDATA 'ok'>"
        "<!ENTITY e2 'v'><!ELEMENT d2 (#PCDATA)><!ATTLIST d2 a CDATA 'ok'>"
        "<!ENTITY e3 'v'><!ELEMENT d3 (#PCDATA)><!ATTLIST d3 a CDATA 'ok'>"
        "<!ENTITY e4 'v'><!ELEMENT d4 (#PCDATA)><!ATTLIST d4 a CDATA 'ok'>"
        "<!ENTITY e5 'v'><!ELEMENT d5 (#PCDATA)><!ATTLIST d5 a CDATA 'ok'>"
        "<!ENTITY e6 'v'><!ELEMENT d6 (#PCDATA)><!ATTLIST d6 a CDATA 'ok'>"
        "<!ENTITY e7 'v'><!ELEMENT d7 (#PCDATA)><!ATTLIST d7 a CDATA 'ok'>"
        "<!ENTITY e8 'v'><!ELEMENT d8 (#PCDATA)><!ATTLIST d8 a CDATA 'ok'>"
        "<!ENTITY e9 'v'><!ELEMENT d9 (#PCDATA)><!ATTLIST d9 a CDATA 'ok'>"
        "<!ENTITY e10 'v'><!ELEMENT d10 (#PCDATA)><!ATTLIST d10 a CDATA 'ok'>"
        "<!ENTITY e11 'v'><!ELEMENT d11 (#PCDATA)><!ATTLIST d11 a CDATA 'ok'>"
        "<!ENTITY e12 'v'><!ELEMENT d12 (#PCDATA)><!ATTLIST d12 a CDATA 'ok'>"
        "<!ENTITY e13 'v'><!ELEMENT d13 (#PCDATA)><!ATTLIST d13 a CDATA 'ok'>"
        "<!ENTITY e14 'v'><!ELEMENT d14 (#PCDATA)><!ATTLIST d14 a CDATA 'ok'>"
        "<!ENTITY e15 'v'><!ELEMENT d15 (#PCDATA)><!ATTLIST d15 a CDATA 'ok'>";
  const char *const rootDoc
      = "<!DOCTYPE root [<!ENTITY % pe SYSTEM 'unused'>%pe;]>"
        "<root>"
        "<d0>&e0;</d0><d1>&e1;</d1><d2>&e2;</d2><d3>&e3;</d3>"
        "<d4>&e4;</d4><d5>&e5;</d5><d6>&e6;</d6><d7>&e7;</d7>"
        "<d8>&e8;</d8><d9>&e9;</d9><d10>&e10;</d10><d11>&e11;</d11>"
        "<d12>&e12;</d12><d13>&e13;</d13><d14>&e14;</d14><d15>&e15;</d15>"
        "</root>";

  XML_Parser root = XML_ParserCreate(NULL);
  assert_true(root != NULL);

  /* External parameter entity parser shares root->m_dtd while root is still
     in XML_INITIALIZED state. */
  XML_Parser pe = XML_ExternalEntityParserCreate(root, NULL, NULL);
  assert_true(pe != NULL);
  assert_true(XML_Parse(pe, dtdDecl, (int)strlen(dtdDecl), XML_TRUE)
              == XML_STATUS_OK);
  XML_ParserFree(pe);

  /* Starting root must preserve the salt so all entities and default
     attributes inserted by pe remain reachable in root->m_dtd. */
  SharedDtdCounts counts = {0, 0};
  XML_SetUserData(root, &counts);
  XML_SetStartElementHandler(root, count_default_attrs_start_element);
  XML_SetCharacterDataHandler(root, count_entity_char_data);
  assert_true(XML_Parse(root, rootDoc, (int)strlen(rootDoc), XML_TRUE)
              == XML_STATUS_OK);
  assert_true(counts.defaultAttrCount == 16);
  assert_true(counts.entityCharCount == 16);

  /* Also verify that after resetting and re-populating shared DTD via a PE
     subparser, changing the hash salt on root is refused before root parses. */
  assert_true(XML_ParserReset(root, NULL) == XML_TRUE);
  pe = XML_ExternalEntityParserCreate(root, NULL, NULL);
  assert_true(pe != NULL);
  assert_true(XML_Parse(pe, dtdDecl, (int)strlen(dtdDecl), XML_TRUE)
              == XML_STATUS_OK);
  XML_ParserFree(pe);

  assert_true(XML_SetHashSalt16Bytes(root, salt2) == XML_FALSE);
#  if defined(XML_TESTING)
  assert_true(xmlSetHashSalt(root, 0) == 0);
  assert_true(xmlSetHashSalt(root, 123) == 0);
#  endif

  counts.defaultAttrCount = 0;
  counts.entityCharCount = 0;
  XML_SetUserData(root, &counts);
  XML_SetStartElementHandler(root, count_default_attrs_start_element);
  XML_SetCharacterDataHandler(root, count_entity_char_data);
  assert_true(XML_Parse(root, rootDoc, (int)strlen(rootDoc), XML_TRUE)
              == XML_STATUS_OK);
  assert_true(counts.defaultAttrCount == 16);
  assert_true(counts.entityCharCount == 16);

  XML_ParserFree(root);
}
END_TEST
#endif /* defined(XML_DTD) */

START_TEST(test_hash_salt_start_parsing_oom_locks_salt) {
  if (g_chunkSize != 0)
    return;

  const uint8_t salt2[16]
      = {16, 15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1};
  const XML_Memory_Handling_Suite memsuite
      = {duff_allocator, duff_reallocator, tracking_free};
  bool sawStartParsingOom = false;

  for (int failAt = 0; failAt < 32; failAt++) {
    g_allocation_count = ALLOC_ALWAYS_SUCCEED;
    g_reallocation_count = REALLOC_ALWAYS_SUCCEED;

    XML_Parser root = XML_ParserCreate_MM(NULL, &memsuite, XCS("!"));
    assert_true(root != NULL);

    g_allocation_count = failAt;
    const enum XML_Status status = XML_Parse(root, "<r/>", 4, XML_TRUE);
    g_allocation_count = ALLOC_ALWAYS_SUCCEED;

    const enum XML_Error errorCode = XML_GetErrorCode(root);
    XML_ParsingStatus parsingStatus;
    XML_GetParsingStatus(root, &parsingStatus);

    XML_Bool salt16Result = XML_TRUE;
#if defined(XML_TESTING)
    int salt0Result = 1;
    int saltNonZeroResult = 1;
#endif
    const bool isStartParsingOom
        = (status == XML_STATUS_ERROR && errorCode == XML_ERROR_NO_MEMORY
           && parsingStatus.parsing == XML_INITIALIZED);
    if (isStartParsingOom) {
      salt16Result = XML_SetHashSalt16Bytes(root, salt2);
#if defined(XML_TESTING)
      salt0Result = xmlSetHashSalt(root, 0);
      saltNonZeroResult = xmlSetHashSalt(root, 123);
#endif
    }

    XML_ParserFree(root);
    assert_true(tracking_report());

    if (isStartParsingOom) {
      /* startParsing() failed under OOM (potentially after inserting "xml"
         into root->m_dtd->prefixes). The salt must already be locked. */
      sawStartParsingOom = true;
      assert_true(salt16Result == XML_FALSE);
#if defined(XML_TESTING)
      assert_true(salt0Result == 0);
      assert_true(saltNonZeroResult == 0);
#endif
    }

    if (status == XML_STATUS_OK)
      break;
  }

  assert_true(sawStartParsingOom);
}
END_TEST

void
make_hash_test_case(Suite *s) {
  TCase *const tc_hash = tcase_create("hash tests");
  suite_add_tcase(s, tc_hash);
  tcase_add_test(tc_hash, test_hash_table);
  tcase_add_test(tc_hash,
                 test_hash_salt_subparser_ns_context_survives_root_start);
  tcase_add_test(tc_hash, test_hash_salt_refused_after_subparser_created);
#if defined(XML_DTD)
  tcase_add_test(tc_hash,
                 test_hash_salt_subparser_shared_dtd_survives_root_start);
#endif
  tcase_add_test(tc_hash, test_hash_salt_start_parsing_oom_locks_salt);
}
