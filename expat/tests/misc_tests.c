/* Tests in the "miscellaneous" test case for the Expat test suite
                            __  __            _
                         ___\ \/ /_ __   __ _| |_
                        / _ \\  /| '_ \ / _` | __|
                       |  __//  \| |_) | (_| | |_
                        \___/_/\_\ .__/ \__,_|\__|
                                 |_| XML parser

   Copyright (c) 2001-2006 Fred L. Drake, Jr. <fdrake@users.sourceforge.net>
   Copyright (c) 2003      Greg Stein <gstein@users.sourceforge.net>
   Copyright (c) 2005-2007 Steven Solie <steven@solie.ca>
   Copyright (c) 2005-2012 Karl Waclawek <karl@waclawek.net>
   Copyright (c) 2016-2026 Sebastian Pipping <sebastian@pipping.org>
   Copyright (c) 2017-2022 Rhodri James <rhodri@wildebeest.org.uk>
   Copyright (c) 2017      Joe Orton <jorton@redhat.com>
   Copyright (c) 2017      José Gutiérrez de la Concha <jose@zeroc.com>
   Copyright (c) 2018      Marco Maggi <marco.maggi-ipsu@poste.it>
   Copyright (c) 2019      David Loffredo <loffredo@steptools.com>
   Copyright (c) 2020      Tim Gates <tim.gates@iress.com>
   Copyright (c) 2021      Donghee Na <donghee.na@python.org>
   Copyright (c) 2023      Sony Corporation / Snild Dolkow <snild@sony.com>
   Copyright (c) 2025      Berkay Eren Ürün <berkay.ueruen@siemens.com>
   Copyright (c) 2026      Matthew Fernandez <matthew.fernandez@gmail.com>
   Copyright (c) 2026      Kartik Kenchi <netliomax25@gmail.com>
   Copyright (c) 2026      Evgeny Kotkov <kotkov@apache.org>
   Copyright (c) 2026      Darren Carreras <carrerasdarren@gmail.com>
   Copyright (c) 2026      Junki Lee <junkilee80@gmail.com>
   Copyright (c) 2026      Pu Cheng <geekshampoo@qq.com>
   Copyright (c) 2026      Basheer Al-Jarrah <basheermazari4@gmail.com>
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

#if defined(NDEBUG)
#  undef NDEBUG /* because test suite relies on assert(...) at the moment */
#endif

#include "expat_config.h"

#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "dummy.h" // for dummy_start_element
#include "expat.h"
#include "internal.h"
#include "minicheck.h"
#include "memcheck.h"
#include "common.h"
#include "ascii.h" /* for ASCII_xxx */
#include "handlers.h"
#include "misc_tests.h"
#include "utfx.h"
#include "../lib/xcs.h"
#include "xmltok.h"

void XMLCALL accumulate_characters_ext_handler(void *userData,
                                               const XML_Char *s, int len);

/* Test that a failure to allocate the parser structure fails gracefully */
START_TEST(test_misc_alloc_create_parser) {
  XML_Memory_Handling_Suite memsuite
      = {duff_allocator, tracking_realloc, tracking_free};
  unsigned int i;
  const unsigned int max_alloc_count = 10;

  /* Something this simple shouldn't need more than 10 allocations */
  for (i = 0; i < max_alloc_count; i++) {
    g_allocation_count = (int)i;
    g_parser = XML_ParserCreate_MM(NULL, &memsuite, NULL);
    if (g_parser != NULL)
      break;
  }
  if (i == 0)
    fail("Parser unexpectedly ignored failing allocator");
  else if (i == max_alloc_count)
    fail("Parser not created with max allocation count");
}
END_TEST

/* Test memory allocation failures for a parser with an encoding */
START_TEST(test_misc_alloc_create_parser_with_encoding) {
  XML_Memory_Handling_Suite memsuite
      = {duff_allocator, tracking_realloc, tracking_free};
  unsigned int i;
  const unsigned int max_alloc_count = 10;

  /* Try several levels of allocation */
  for (i = 0; i < max_alloc_count; i++) {
    g_allocation_count = (int)i;
    g_parser = XML_ParserCreate_MM(XCS("us-ascii"), &memsuite, NULL);
    if (g_parser != NULL)
      break;
  }
  if (i == 0)
    fail("Parser ignored failing allocator");
  else if (i == max_alloc_count)
    fail("Parser not created with max allocation count");
}
END_TEST

/* Test that freeing a NULL parser doesn't cause an explosion.
 * (Not actually tested anywhere else)
 */
START_TEST(test_misc_null_parser) {
  XML_ParserFree(NULL);
}
END_TEST

#if defined(__has_feature)
#  if __has_feature(undefined_behavior_sanitizer)
#    define EXPAT_TESTS_UBSAN 1
#  else
#    define EXPAT_TESTS_UBSAN 0
#  endif
#else
#  define EXPAT_TESTS_UBSAN 0
#endif

/* Test that XML_ErrorString rejects out-of-range codes */
START_TEST(test_misc_error_string) {
#if ! EXPAT_TESTS_UBSAN // because this would trigger UBSan
  union {
    enum XML_Error xml_error;
    int integer;
  } trickery;

  assert_true(sizeof(enum XML_Error) == sizeof(int)); // self-test

  trickery.integer = -1;
  if (XML_ErrorString(trickery.xml_error) != NULL)
    fail("Negative error code not rejected");

  trickery.integer = 100;
  if (XML_ErrorString(trickery.xml_error) != NULL)
    fail("Large error code not rejected");
#endif
}
END_TEST

/* Test that XML_ErrorString has a message for every known error code */
START_TEST(test_misc_error_string_known_codes) {
  if (XML_ErrorString(XML_ERROR_NONE) != NULL)
    fail("XML_ERROR_NONE got a message");

  for (int i = XML_ERROR_NO_MEMORY; i <= XML_ERROR_NOT_SAFE_TO_START; i++) {
    set_subtest("error code %d", i);
    const XML_LChar *const message = XML_ErrorString((enum XML_Error)i);
    if (message == NULL)
      fail("Known error code got no message");
    if (message[0] == 0)
      fail("Known error code got an empty message");
  }
}
END_TEST

/* Test the version information is consistent */

/* Since we are working in XML_LChars (potentially 16-bits), we
 * can't use the standard C library functions for character
 * manipulation and have to roll our own.
 */
static int
parse_version(const XML_LChar *version_text,
              XML_Expat_Version *version_struct) {
  if (! version_text)
    return XML_FALSE;

  while (*version_text != 0x00) {
    if (*version_text >= ASCII_0 && *version_text <= ASCII_9)
      break;
    version_text++;
  }
  if (*version_text == 0x00)
    return XML_FALSE;

  /* version_struct->major = strtoul(version_text, 10, &version_text) */
  version_struct->major = 0;
  while (*version_text >= ASCII_0 && *version_text <= ASCII_9) {
    version_struct->major
        = 10 * version_struct->major + (*version_text++ - ASCII_0);
  }
  if (*version_text++ != ASCII_PERIOD)
    return XML_FALSE;

  /* Now for the minor version number */
  version_struct->minor = 0;
  while (*version_text >= ASCII_0 && *version_text <= ASCII_9) {
    version_struct->minor
        = 10 * version_struct->minor + (*version_text++ - ASCII_0);
  }
  if (*version_text++ != ASCII_PERIOD)
    return XML_FALSE;

  /* Finally the micro version number */
  version_struct->micro = 0;
  while (*version_text >= ASCII_0 && *version_text <= ASCII_9) {
    version_struct->micro
        = 10 * version_struct->micro + (*version_text++ - ASCII_0);
  }
  if (*version_text != 0x00)
    return XML_FALSE;
  return XML_TRUE;
}

static int
versions_equal(const XML_Expat_Version *first,
               const XML_Expat_Version *second) {
  return (first->major == second->major && first->minor == second->minor
          && first->micro == second->micro);
}

START_TEST(test_misc_version) {
  XML_Expat_Version read_version = XML_ExpatVersionInfo();
  /* Silence compiler warning with the following assignment */
  XML_Expat_Version parsed_version = {0, 0, 0};
  const XML_LChar *version_text = XML_ExpatVersion();

  if (version_text == NULL)
    fail("Could not obtain version text");
  assert(version_text != NULL);
  if (! parse_version(version_text, &parsed_version))
    fail("Unable to parse version text");
  if (! versions_equal(&read_version, &parsed_version))
    fail("Version mismatch");

  if (xcscmp(version_text, XCS("expat_2.11.0"))
      != 0) /* needs bump on releases */
    fail("XML_*_VERSION in expat.h out of sync?\n");
}
END_TEST

/* Test feature information */
START_TEST(test_misc_features) {
  const XML_Feature *features = XML_GetFeatureList();

  /* Prevent problems with double-freeing parsers */
  g_parser = NULL;
  if (features == NULL) {
    fail("Failed to get feature information");
  } else {
    /* Loop through the features checking what we can */
    while (features->feature != XML_FEATURE_END) {
      switch (features->feature) {
      case XML_FEATURE_SIZEOF_XML_CHAR:
        if (features->value != sizeof(XML_Char))
          fail("Incorrect size of XML_Char");
        break;
      case XML_FEATURE_SIZEOF_XML_LCHAR:
        if (features->value != sizeof(XML_LChar))
          fail("Incorrect size of XML_LChar");
        break;
      default:
        break;
      }
      features++;
    }
  }
}
END_TEST

/* Regression test for GitHub Issue #17: memory leak parsing attribute
 * values with mixed bound and unbound namespaces.
 */
START_TEST(test_misc_attribute_leak) {
  const char *text = "<D xmlns:L=\"D\" l:a='' L:a=''/>";
  XML_Memory_Handling_Suite memsuite
      = {tracking_malloc, tracking_realloc, tracking_free};

  g_parser = XML_ParserCreate_MM(XCS("UTF-8"), &memsuite, XCS("\n"));
  expect_failure(text, XML_ERROR_UNBOUND_PREFIX, "Unbound prefixes not found");
  XML_ParserFree(g_parser);
  /* Prevent the teardown trying to double free */
  g_parser = NULL;

  if (! tracking_report())
    fail("Memory leak found");
}
END_TEST

static void
check_for_isolated_surrogates(void *userData, const XML_Char *s, int len) {
  UNUSED_P(userData);
#ifdef XML_UNICODE
  // The last unit must not be a high surrogate (or we would serve
  // isolated surrogate non-characters to the application using Expat).
  assert_true(len >= 1);
  const XML_Char lastUnit = s[len - 1];
  const bool isHighSurrogate = (0xD800 <= lastUnit && lastUnit <= 0xDBFF);
  assert_true(! isHighSurrogate);
#else
  UNUSED_P(s);
  UNUSED_P(len);
#endif
}

// Idea by Cameron Sparks
START_TEST(test_misc_utf16_no_trailing_high_surrogate) {
  // Speed things up
  if (g_chunkSize != 0
#if defined(XML_TESTING)
      || g_reparseDeferralEnabledDefault
#endif
  )
    return;

  uint8_t buffer[10000];
  uint8_t *writer = buffer;

  // NOTE: We want the opposite of native endianness so that
  //       conversion needs to be run.
  const Endianness endianness = OPPOSITE_ENDIAN;

  writer += encodeCharUtf16('<', writer, endianness);
  writer += encodeCharUtf16('a', writer, endianness);
  writer += encodeCharUtf16('>', writer, endianness);
  for (size_t i = 1; i <= 1023; i++)
    writer += encodeCharUtf16('b', writer, endianness);
  writer += encodeCharUtf16(0x1F600, writer, endianness);
  writer += encodeCharUtf16('<', writer, endianness);
  writer += encodeCharUtf16('/', writer, endianness);
  writer += encodeCharUtf16('a', writer, endianness);
  writer += encodeCharUtf16('>', writer, endianness);
  assert_true(writer <= buffer + sizeof(buffer));

  XML_Parser parser = XML_ParserCreate(NULL);

  XML_SetCharacterDataHandler(parser, check_for_isolated_surrogates);
  assert_true(XML_Parse64_SINGLE_BYTES(parser, (const char *)buffer,
                                       writer - buffer, /*isFinal*/ XML_TRUE)
              == XML_STATUS_OK);

  XML_ParserFree(parser);
}
END_TEST

/* Test parser created for UTF-16LE is successful */
START_TEST(test_misc_utf16le) {
  const char text[] =
      /* <?xml version='1.0'?><q>Hi</q> */
      "<\0?\0x\0m\0l\0 \0"
      "v\0e\0r\0s\0i\0o\0n\0=\0'\0\x31\0.\0\x30\0'\0?\0>\0"
      "<\0q\0>\0H\0i\0<\0/\0q\0>\0";
  const XML_Char *expected = XCS("Hi");
  CharData storage;

  g_parser = XML_ParserCreate(XCS("UTF-16LE"));
  if (g_parser == NULL)
    fail("Parser not created");

  CharData_Init(&storage);
  XML_SetUserData(g_parser, &storage);
  XML_SetCharacterDataHandler(g_parser, accumulate_characters);
  if (XML_Parse_SINGLE_BYTES(g_parser, text, (int)sizeof(text) - 1, XML_TRUE)
      == XML_STATUS_ERROR)
    xml_failure(g_parser);
  CharData_CheckXMLChars(&storage, expected);
}
END_TEST

/* U+1F600, written as escapes on purpose: a \U escape in a narrow string
   literal cannot be represented in the code page that the Windows CI builds
   with, and there it is a warning turned into an error (C4566). */
#ifdef XML_UNICODE_WCHAR_T
#  define MISC_EMOJI XCS("\U0001F600")
#else
#  define MISC_EMOJI "\xF0\x9F\x98\x80"
#endif

/* A byte order mark decides; without one, an encoding named out-of-band that
 * fixes a byte order decides, and is not replaced by a guess from the NUL
 * bytes of the document.  `UTF-16` fixes no byte order, so it keeps the guess.
 * See https://github.com/libexpat/libexpat/issues/1574
 */
START_TEST(test_misc_protocol_encoding_beats_utf16_detection_issue_1574) {
  /* <q>😀</q>, with the emoji so that ASCII-only content cannot pass by
     accident in the cases that must decode UTF-16. */
  static const char ascii[] = "<q>Hi</q>";
  static const char utf8[] = "<q>\xF0\x9F\x98\x80</q>";
  static const char utf8_bom[] = "\xEF\xBB\xBF<q>\xF0\x9F\x98\x80</q>";
  static const char utf16le[] = "<\0q\0>\0\x3D\xD8\x00\xDE<\0/\0q\0>\0";
  static const char utf16be[] = "\0<\0q\0>\xD8\x3D\xDE\x00\0<\0/\0q\0>";
  static const char utf16le_bom[]
      = "\xFF\xFE<\0q\0>\0\x3D\xD8\x00\xDE<\0/\0q\0>\0";
  static const char utf16be_bom[]
      = "\xFE\xFF\0<\0q\0>\xD8\x3D\xDE\x00\0<\0/\0q\0>";
  const XML_Char *const emoji = MISC_EMOJI;

  struct TestCase {
    const char *name;
    const XML_Char *encoding; /* NULL: no encoding named out-of-band */
    const char *data;
    size_t len;
    enum XML_Error expectedError; /* XML_ERROR_NONE: the document parses */
    const XML_Char *expectedText; /* only used when the document parses */
  };

  const struct TestCase cases[] = {
      /* Without an encoding named out-of-band, detection is unchanged. */
      {"no encoding, UTF-16LE", NULL, utf16le, sizeof(utf16le) - 1,
       XML_ERROR_NONE, emoji},
      {"no encoding, UTF-16BE", NULL, utf16be, sizeof(utf16be) - 1,
       XML_ERROR_NONE, emoji},

      /* A named encoding that fixes the byte order is not replaced. */
      {"US-ASCII, UTF-16LE", XCS("US-ASCII"), utf16le, sizeof(utf16le) - 1,
       XML_ERROR_INVALID_TOKEN, NULL},
      {"US-ASCII, UTF-16BE", XCS("US-ASCII"), utf16be, sizeof(utf16be) - 1,
       XML_ERROR_INVALID_TOKEN, NULL},
      {"UTF-8, UTF-16LE", XCS("UTF-8"), utf16le, sizeof(utf16le) - 1,
       XML_ERROR_INVALID_TOKEN, NULL},
      {"ISO-8859-1, UTF-16LE", XCS("ISO-8859-1"), utf16le, sizeof(utf16le) - 1,
       XML_ERROR_INVALID_TOKEN, NULL},
      {"UTF-16BE, UTF-16LE", XCS("UTF-16BE"), utf16le, sizeof(utf16le) - 1,
       XML_ERROR_SYNTAX, NULL},
      {"UTF-16LE, UTF-16BE", XCS("UTF-16LE"), utf16be, sizeof(utf16be) - 1,
       XML_ERROR_SYNTAX, NULL},

      /* "UTF-16" fixes no byte order, so without a byte order mark its byte
         order still comes from the initial bytes, and both orders parse. */
      {"UTF-16, UTF-16LE", XCS("UTF-16"), utf16le, sizeof(utf16le) - 1,
       XML_ERROR_NONE, emoji},
      {"UTF-16, UTF-16BE", XCS("UTF-16"), utf16be, sizeof(utf16be) - 1,
       XML_ERROR_NONE, emoji},

      /* A byte order mark makes bare "UTF-16" unambiguous, and still wins. */
      {"UTF-16, UTF-16LE BOM", XCS("UTF-16"), utf16le_bom,
       sizeof(utf16le_bom) - 1, XML_ERROR_NONE, emoji},
      {"UTF-16, UTF-16BE BOM", XCS("UTF-16"), utf16be_bom,
       sizeof(utf16be_bom) - 1, XML_ERROR_NONE, emoji},

      /* A named encoding that matches the document keeps working. */
      {"US-ASCII, ASCII", XCS("US-ASCII"), ascii, sizeof(ascii) - 1,
       XML_ERROR_NONE, XCS("Hi")},
      {"UTF-8, UTF-8", XCS("UTF-8"), utf8, sizeof(utf8) - 1, XML_ERROR_NONE,
       emoji},
      {"UTF-16LE, UTF-16LE", XCS("UTF-16LE"), utf16le, sizeof(utf16le) - 1,
       XML_ERROR_NONE, emoji},
      {"UTF-16BE, UTF-16BE", XCS("UTF-16BE"), utf16be, sizeof(utf16be) - 1,
       XML_ERROR_NONE, emoji},

      /* A byte order mark still takes precedence over a named encoding. */
      {"US-ASCII, UTF-8 BOM", XCS("US-ASCII"), utf8_bom, sizeof(utf8_bom) - 1,
       XML_ERROR_NONE, emoji},
      {"UTF-8, UTF-16LE BOM", XCS("UTF-8"), utf16le_bom,
       sizeof(utf16le_bom) - 1, XML_ERROR_NONE, emoji},
      {"UTF-16LE, UTF-16BE BOM", XCS("UTF-16LE"), utf16be_bom,
       sizeof(utf16be_bom) - 1, XML_ERROR_NONE, emoji},
  };

  CharData storage;

  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    const struct TestCase *const t = &cases[i];

    set_subtest("%s", t->name);

    XML_Parser parser = XML_ParserCreate(t->encoding);
    assert_true(parser != NULL);
    CharData_Init(&storage);
    XML_SetUserData(parser, &storage);
    XML_SetCharacterDataHandler(parser, accumulate_characters);
    const enum XML_Status status
        = XML_Parse64_SINGLE_BYTES(parser, t->data, t->len, XML_TRUE);
    const enum XML_Status expectedStatus = (t->expectedError == XML_ERROR_NONE)
                                               ? XML_STATUS_OK
                                               : XML_STATUS_ERROR;
    assert_true(status == expectedStatus);
    assert_true(XML_GetErrorCode(parser) == t->expectedError);
    if (t->expectedError == XML_ERROR_NONE)
      CharData_CheckXMLChars(&storage, t->expectedText);
    XML_ParserFree(parser);
  }

  /* XML_SetEncoding sets the same name that XML_ParserCreate would take, and
     the encoding has to win the same way. */
  set_subtest("XML_SetEncoding, UTF-16BE vs UTF-16LE");
  XML_Parser parser = XML_ParserCreate(NULL);
  assert_true(parser != NULL);
  assert_true(XML_SetEncoding(parser, XCS("UTF-16BE")) == XML_STATUS_OK);
  const enum XML_Status status = XML_Parse64_SINGLE_BYTES(
      parser, utf16le, sizeof(utf16le) - 1, XML_TRUE);
  assert_true(status == XML_STATUS_ERROR);
  assert_true(XML_GetErrorCode(parser) == XML_ERROR_SYNTAX);
  XML_ParserFree(parser);

  /* Bare "UTF-16" takes the detection path from that entry point too. */
  set_subtest("XML_SetEncoding, UTF-16 with UTF-16LE bytes");
  parser = XML_ParserCreate(NULL);
  assert_true(parser != NULL);
  assert_true(XML_SetEncoding(parser, XCS("UTF-16")) == XML_STATUS_OK);
  CharData_Init(&storage);
  XML_SetUserData(parser, &storage);
  XML_SetCharacterDataHandler(parser, accumulate_characters);
  assert_true(XML_Parse64_SINGLE_BYTES(parser, utf16le, sizeof(utf16le) - 1,
                                       XML_TRUE)
              == XML_STATUS_OK);
  CharData_CheckXMLChars(&storage, emoji);
  XML_ParserFree(parser);
}
END_TEST

/* An encoding from the unknown encoding handler is used as given: neither a
 * byte order mark nor an initial UTF-16 byte pattern takes precedence over
 * it.  See `XML_SetUnknownEncodingHandler` in the API reference.
 */
static int XMLCALL
miscLatin1EncodingHandler(void *data, const XML_Char *name,
                          XML_Encoding *info) {
  UNUSED_P(data);
  UNUSED_P(name);
  for (int i = 0; i < 256; i++)
    info->map[i] = i;
  info->data = NULL;
  info->convert = NULL;
  info->release = NULL;
  return XML_STATUS_OK;
}

START_TEST(test_misc_unknown_encoding_handler_used_as_given) {
  /* <q>Hi</q> */
  static const char ascii[] = "<q>Hi</q>";
  static const char utf8_bom[] = "\xEF\xBB\xBF<q>Hi</q>";
  static const char utf16le[] = "<\0q\0>\0H\0i\0<\0/\0q\0>\0";

  struct TestCase {
    const char *name;
    const char *data;
    size_t len;
    enum XML_Error expectedError; /* XML_ERROR_NONE: the document parses */
  };

  const struct TestCase cases[] = {
      {"plain ASCII", ascii, sizeof(ascii) - 1, XML_ERROR_NONE},
      /* The handler maps 0xEF to a character, so the BOM is data. */
      {"UTF-8 BOM", utf8_bom, sizeof(utf8_bom) - 1, XML_ERROR_INVALID_TOKEN},
      /* NUL is a character to the handler, so nothing is read as UTF-16. */
      {"BOM-less UTF-16LE", utf16le, sizeof(utf16le) - 1,
       XML_ERROR_INVALID_TOKEN},
  };

  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    const struct TestCase *const t = &cases[i];

    set_subtest("%s", t->name);

    XML_Parser parser = XML_ParserCreate(XCS("x-unknown-encoding"));
    assert_true(parser != NULL);
    XML_SetUnknownEncodingHandler(parser, miscLatin1EncodingHandler, NULL);
    const enum XML_Status status
        = XML_Parse64_SINGLE_BYTES(parser, t->data, t->len, XML_TRUE);
    const enum XML_Status expectedStatus = (t->expectedError == XML_ERROR_NONE)
                                               ? XML_STATUS_OK
                                               : XML_STATUS_ERROR;
    assert_true(status == expectedStatus);
    assert_true(XML_GetErrorCode(parser) == t->expectedError);
    XML_ParserFree(parser);
  }
}
END_TEST

/* An external parsed entity keeps its own rules: this change is about the
 * document entity only.  The initial-byte pattern still beats the encoding
 * argument for some arguments and still loses to it for others, exactly as
 * before.  Both directions are pinned here, because a status check alone
 * cannot tell the two readings apart: both are well-formed documents.
 * The probe travels as parser user data; no globals are needed for it.
 */
struct MiscEntityProbe {
  const XML_Char *argument;
  int elements;
  CharData text;
};

static void XMLCALL
miscEntityStartElement(void *userData, const XML_Char *name,
                       const XML_Char **atts) {
  struct MiscEntityProbe *const probe = (struct MiscEntityProbe *)userData;
  UNUSED_P(name);
  UNUSED_P(atts);
  probe->elements++;
}

static void XMLCALL
miscEntityCharacterData(void *userData, const XML_Char *s, int len) {
  struct MiscEntityProbe *const probe = (struct MiscEntityProbe *)userData;
  CharData_AppendXMLChars(&probe->text, s, len);
}

static int XMLCALL
processUtf16leEntityWithArgument(XML_Parser parser, const XML_Char *context,
                                 const XML_Char *base, const XML_Char *systemId,
                                 const XML_Char *publicId) {
  const char entity[] = "<\0q\0>\0H\0i\0<\0/\0q\0>\0";
  struct MiscEntityProbe *const probe
      = (struct MiscEntityProbe *)XML_GetUserData(parser);
  UNUSED_P(base);
  UNUSED_P(systemId);
  UNUSED_P(publicId);

  XML_Parser subParser
      = XML_ExternalEntityParserCreate(parser, context, probe->argument);
  assert_true(subParser != NULL);
  XML_SetUserData(subParser, probe);
  XML_SetCharacterDataHandler(subParser, miscEntityCharacterData);
  XML_SetStartElementHandler(subParser, miscEntityStartElement);
  assert_true(XML_Parse64_SINGLE_BYTES(subParser, entity, sizeof(entity) - 1,
                                       XML_TRUE)
              == XML_STATUS_OK);
  assert_true(XML_GetErrorCode(subParser) == XML_ERROR_NONE);
  XML_ParserFree(subParser);

  return XML_STATUS_OK;
}

START_TEST(test_misc_external_entity_keeps_utf16_detection) {
  const char *const doc = "<!DOCTYPE doc [\n"
                          "  <!ENTITY utf16le SYSTEM 'one'>\n"
                          "]>\n"
                          "<doc>&utf16le;</doc>\n";

  struct TestCase {
    const char *name;
    const XML_Char *argument;
    int expectedElements;
    const XML_Char *expectedText; /* NULL: character data is not asserted */
  };

  const struct TestCase cases[] = {
      /* The pattern wins: these arguments would reject the NUL bytes. */
      {"US-ASCII argument loses to the pattern", XCS("US-ASCII"), 1, XCS("Hi")},
      {"UTF-8 argument loses to the pattern", XCS("UTF-8"), 1, XCS("Hi")},
      /* The argument wins: the same bytes are read as big-endian, so no
         element is ever opened and the data is not "Hi". */
      {"UTF-16BE argument wins", XCS("UTF-16BE"), 0, NULL},
  };

  struct MiscEntityProbe probe;

  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    const struct TestCase *const t = &cases[i];

    set_subtest("%s", t->name);

    probe.argument = t->argument;
    probe.elements = 0;
    CharData_Init(&probe.text);
    XML_Parser parser = XML_ParserCreate(NULL);
    assert_true(parser != NULL);
    XML_SetUserData(parser, &probe);
    XML_SetExternalEntityRefHandler(parser, processUtf16leEntityWithArgument);
    assert_true(XML_Parse64_SINGLE_BYTES(parser, doc, strlen(doc), XML_TRUE)
                == XML_STATUS_OK);
    XML_ParserFree(parser);

    assert_true(probe.elements == t->expectedElements);
    if (t->expectedText != NULL)
      CharData_CheckXMLChars(&probe.text, t->expectedText);
  }
}
END_TEST

START_TEST(test_misc_utf16_conversion) {
#if defined(XML_TESTING) // functions XmlGet*Encoding* are not public API
  // Speed things up, the test does not use `XML_Parser`.
  if (g_chunkSize != 0
#  if defined(XML_TESTING)
      || g_reparseDeferralEnabledDefault
#  endif
  )
    return;

#  if defined(XML_NS)
  const ENCODING *const utf16le = XmlGetUtf16LittleEndianEncodingNS();
  const ENCODING *const utf16be = XmlGetUtf16BigEndianEncodingNS();
  const ENCODING *const utf16native = XmlGetUtf16InternalEncodingNS();
#  else
  const ENCODING *const utf16le = XmlGetUtf16LittleEndianEncoding();
  const ENCODING *const utf16be = XmlGetUtf16BigEndianEncoding();
  const ENCODING *const utf16native = XmlGetUtf16InternalEncoding();
#  endif

  const char *const eightBytesLittleEndian = "A\x00\x00\xd8\x00\xdc"
                                             "B\x00";
  const char *const eightBytesBigEndian = "\x00"
                                          "A\xd8\x00\xdc\x00\x00"
                                          "B";

  const size_t expectedOutputBytesFor[] = {
      // 1  2  3  4  5  6  7, 8, 9, 10
      0, 0, 2, 2, 2, 2, 6, 6, 8, 8, 8,
  };

  struct TestCase {
    const ENCODING *encoding;
    const char *input;
  };

  struct TestCase testCases[] = {
      {utf16le, eightBytesLittleEndian},
      {utf16be, eightBytesBigEndian},
      {utf16native,
#  if BYTEORDER == 1234
       eightBytesLittleEndian
#  elif BYTEORDER == 4321
       eightBytesBigEndian
#  endif
      },
  };

  unsigned short output[5];

  for (size_t i = 0; i < sizeof(testCases) / sizeof(testCases[0]); i++) {
    const char *const input = testCases[i].input;
    const ENCODING *const encoding = testCases[i].encoding;

    for (size_t j = 0; j <= sizeof(output); j++) {
      memset(output, 0xFF, sizeof(output));
      const char *inputStart = input;
      unsigned short *outputStart = output;

      const enum XML_Convert_Result actualResult = encoding->utf16Convert(
          encoding, &inputStart, input + 8, &outputStart, output + j / 2);
      const enum XML_Convert_Result expectedResult
          = (j < 8) ? XML_CONVERT_OUTPUT_EXHAUSTED : XML_CONVERT_COMPLETED;
      assert_true(actualResult == expectedResult);

      const size_t expectedBytesWritten = expectedOutputBytesFor[j];
      const size_t actualBytesWritten
          = ((unsigned short *)memchr(output, 0xFF, sizeof(output)) - output)
            * sizeof(short);
      assert_true(actualBytesWritten == expectedBytesWritten);
    }
  }
#endif
}
END_TEST

// Test based on an idea by Nick Wellnhofer
static int
processBadExternalUtf16Reference(XML_Parser parser, const XML_Char *context,
                                 const XML_Char *base, const XML_Char *systemId,
                                 const XML_Char *publicId) {
  UNUSED_P(base);
  UNUSED_P(systemId);
  UNUSED_P(publicId);

  // This is a UTF-16LE BOM (two bytes), ']' (two bytes), and an incomplete
  // character
  const char doc[] = "\xff\xfe\x5d\x00\x41";

  XML_Parser subParser = XML_ExternalEntityParserCreate(parser, context, NULL);
  assert_true(subParser != NULL);

  assert_true(XML_Parse64_SINGLE_BYTES(subParser, doc,
                                       sizeof(doc) - /*terminator*/ 1,
                                       /*isFinal=*/XML_TRUE)
              == XML_STATUS_ERROR);
  assert_true(XML_GetErrorCode(subParser) == XML_ERROR_UNCLOSED_TOKEN);

  XML_ParserFree(subParser);

  return XML_STATUS_ERROR;
}

START_TEST(test_misc_bad_external_utf16) {
  const char *const doc = "<!DOCTYPE doc [\n"
                          "  <!ENTITY utf16le SYSTEM 'one'>\n"
                          "]>\n"
                          "<doc>&utf16le;</doc>\n";

  XML_Parser parser = XML_ParserCreate(NULL);
  assert_true(parser != NULL);
  XML_SetExternalEntityRefHandler(parser, processBadExternalUtf16Reference);

#if XML_GE == 1
  const enum XML_Error expectedError = XML_ERROR_EXTERNAL_ENTITY_HANDLING;
#else
  const enum XML_Error expectedError = XML_ERROR_NONE;
#endif
  const enum XML_Status expectedStatus
      = ((expectedError == XML_ERROR_NONE) ? XML_STATUS_OK : XML_STATUS_ERROR);

  assert_true(
      XML_Parse64_SINGLE_BYTES(parser, doc, strlen(doc), /*isFinal=*/XML_TRUE)
      == expectedStatus);
  assert_true(XML_GetErrorCode(parser) == expectedError);

  XML_ParserFree(parser);
}
END_TEST

// Idea by Nick Wellnhofer
START_TEST(test_misc_incomplete_utf16) {
  XML_Parser parser = XML_ParserCreate(NULL);
  const char doc[] = "\xff\xfe\x3c\x00\x61\x00\x2f\x00\x3e\x00\x0d\x00\x0d";
  assert_true(XML_Parse64_SINGLE_BYTES(parser, doc,
                                       sizeof(doc) - /*terminator*/ 1,
                                       /*isFinal=*/XML_TRUE)
              == XML_STATUS_ERROR);
  assert_true(XML_GetErrorCode(parser) == XML_ERROR_UNCLOSED_TOKEN);
  XML_ParserFree(parser);
}
END_TEST

START_TEST(test_misc_stop_during_end_handler_issue_240_1) {
  XML_Parser parser;
  DataIssue240 *mydata;
  enum XML_Status result;
  const char *const doc1 = "<doc><e1/><e><foo/></e></doc>";

  parser = XML_ParserCreate(NULL);
  XML_SetElementHandler(parser, start_element_issue_240, end_element_issue_240);
  mydata = malloc(sizeof(DataIssue240));
  assert_true(mydata != NULL);
  mydata->parser = parser;
  mydata->deep = 0;
  XML_SetUserData(parser, mydata);

  result = XML_Parse_SINGLE_BYTES(parser, doc1, (int)strlen(doc1), 1);
  XML_ParserFree(parser);
  free(mydata);
  if (result != XML_STATUS_ERROR)
    fail("Stopping the parser did not work as expected");
}
END_TEST

START_TEST(test_misc_stop_during_end_handler_issue_240_2) {
  XML_Parser parser;
  DataIssue240 *mydata;
  enum XML_Status result;
  const char *const doc2 = "<doc><elem/></doc>";

  parser = XML_ParserCreate(NULL);
  XML_SetElementHandler(parser, start_element_issue_240, end_element_issue_240);
  mydata = malloc(sizeof(DataIssue240));
  assert_true(mydata != NULL);
  mydata->parser = parser;
  mydata->deep = 0;
  XML_SetUserData(parser, mydata);

  result = XML_Parse_SINGLE_BYTES(parser, doc2, (int)strlen(doc2), 1);
  XML_ParserFree(parser);
  free(mydata);
  if (result != XML_STATUS_ERROR)
    fail("Stopping the parser did not work as expected");
}
END_TEST

START_TEST(test_misc_deny_internal_entity_closing_doctype_issue_317) {
  const char *const inputOne
      = "<!DOCTYPE d [\n"
        "<!ENTITY % element_d '<!ELEMENT d (#PCDATA)*>'>\n"
        "%element_d;\n"
        "<!ENTITY % e ']><d/>'>\n"
        "\n"
        "%e;";
  const char *const inputTwo
      = "<!DOCTYPE d [\n"
        "<!ENTITY % element_d '<!ELEMENT d (#PCDATA)*>'>\n"
        "%element_d;\n"
        "<!ENTITY % e1 ']><d/>'><!ENTITY % e2 '&#37;e1;'>\n"
        "\n"
        "%e2;";
  const char *const inputThree
      = "<!DOCTYPE d [\n"
        "<!ENTITY % element_d '<!ELEMENT d (#PCDATA)*>'>\n"
        "%element_d;\n"
        "<!ENTITY % e ']><d'>\n"
        "\n"
        "%e;/>";
  const char *const inputIssue317
      = "<!DOCTYPE doc [\n"
        "<!ENTITY % element_doc '<!ELEMENT doc (#PCDATA)*>'>\n"
        "%element_doc;\n"
        "<!ENTITY % foo ']>\n"
        "<doc>Hell<oc (#PCDATA)*>'>\n"
        "%foo;\n"
        "]>\n"
        "<doc>Hello, world</dVc>";

  const char *const inputs[] = {inputOne, inputTwo, inputThree, inputIssue317};
  const XML_Bool suspendOrNot[] = {XML_FALSE, XML_TRUE};
  size_t inputIndex = 0;

  for (; inputIndex < sizeof(inputs) / sizeof(inputs[0]); inputIndex++) {
    for (size_t suspendOrNotIndex = 0;
         suspendOrNotIndex < sizeof(suspendOrNot) / sizeof(suspendOrNot[0]);
         suspendOrNotIndex++) {
      const char *const input = inputs[inputIndex];
      const XML_Bool suspend = suspendOrNot[suspendOrNotIndex];
      if (suspend && (g_chunkSize > 0)) {
        // We cannot use XML_Parse_SINGLE_BYTES below due to suspension, and
        // so chunk sizes >0 would only repeat the very same test
        // due to use of plain XML_Parse; we are saving upon that runtime:
        return;
      }

      set_subtest("[input=%d suspend=%s] %s", (int)inputIndex,
                  suspend ? "true" : "false", input);
      XML_Parser parser;
      enum XML_Status parseResult;
      int setParamEntityResult;
      uint64_t lineNumber;
      uint64_t columnNumber;

      parser = XML_ParserCreate(NULL);
      setParamEntityResult
          = XML_SetParamEntityParsing(parser, XML_PARAM_ENTITY_PARSING_ALWAYS);
      if (setParamEntityResult != 1)
        fail("Failed to set XML_PARAM_ENTITY_PARSING_ALWAYS.");

      if (suspend) {
        XML_SetUserData(parser, parser);
        XML_SetElementDeclHandler(parser, suspend_after_element_declaration);
      }

      if (suspend) {
        // can't use SINGLE_BYTES here, because it'll return early on
        // suspension, and we won't know exactly how much input we actually
        // managed to give Expat.
        parseResult = XML_Parse(parser, input, (int)strlen(input), 0);

        while (parseResult == XML_STATUS_SUSPENDED) {
          parseResult = XML_ResumeParser(parser);
        }

        if (parseResult != XML_STATUS_ERROR) {
          // can't use SINGLE_BYTES here, because it'll return early on
          // suspension, and we won't know exactly how much input we actually
          // managed to give Expat.
          parseResult = XML_Parse(parser, "", 0, 1);
        }

        while (parseResult == XML_STATUS_SUSPENDED) {
          parseResult = XML_ResumeParser(parser);
        }
      } else {
        parseResult
            = XML_Parse_SINGLE_BYTES(parser, input, (int)strlen(input), 0);

        if (parseResult != XML_STATUS_ERROR) {
          parseResult = XML_Parse_SINGLE_BYTES(parser, "", 0, 1);
        }
      }

      if (parseResult != XML_STATUS_ERROR) {
        fail("Parsing was expected to fail but succeeded.");
      }

      if (XML_GetErrorCode(parser) != XML_ERROR_INVALID_TOKEN)
        fail("Error code does not match XML_ERROR_INVALID_TOKEN");

      lineNumber = XML_GetCurrentLineNumber64(parser);
      if (lineNumber != 6)
        fail("XML_GetCurrentLineNumber64 does not work as expected.");

      columnNumber = XML_GetCurrentColumnNumber64(parser);
      if (columnNumber != 0)
        fail("XML_GetCurrentColumnNumber64 does not work as expected.");

      XML_ParserFree(parser);
    }
  }
}
END_TEST

START_TEST(test_misc_tag_mismatch_reset_leak) {
#ifdef XML_NS
  const char *const text = "<open xmlns='https://namespace1.test'></close>";
  XML_Parser parser = XML_ParserCreateNS(NULL, XCS('\n'));

  if (XML_Parse_SINGLE_BYTES(parser, text, (int)strlen(text), XML_TRUE)
      != XML_STATUS_ERROR)
    fail("Call to parse was expected to fail");
  if (XML_GetErrorCode(parser) != XML_ERROR_TAG_MISMATCH)
    fail("Call to parse was expected to fail from a closing tag mismatch");

  XML_ParserReset(parser, NULL);

  if (XML_Parse_SINGLE_BYTES(parser, text, (int)strlen(text), XML_TRUE)
      != XML_STATUS_ERROR)
    fail("Call to parse was expected to fail");
  if (XML_GetErrorCode(parser) != XML_ERROR_TAG_MISMATCH)
    fail("Call to parse was expected to fail from a closing tag mismatch");

  XML_ParserFree(parser);
#endif
}
END_TEST

START_TEST(test_misc_create_external_entity_parser_with_null_context) {
  // With XML_DTD undefined, the only supported case of external entities
  // is pattern "<!ENTITY entity123 SYSTEM 'filename123'>". A NULL context
  // was causing a segfault through a null pointer dereference in function
  // setContext, previously.
  XML_Parser parser = XML_ParserCreate(NULL);
  XML_Parser ext_parser = XML_ExternalEntityParserCreate(parser, NULL, NULL);
#ifdef XML_DTD
  assert_true(ext_parser != NULL);
  XML_ParserFree(ext_parser);
#else
  assert_true(ext_parser == NULL);
#endif /* XML_DTD */
  XML_ParserFree(parser);
}
END_TEST

START_TEST(test_misc_general_entities_support) {
  const char *const doc
      = "<!DOCTYPE r [\n"
        "<!ENTITY e1 'v1'>\n"
        "<!ENTITY e2 SYSTEM 'v2'>\n"
        "]>\n"
        "<r a1='[&e1;]'>[&e1;][&e2;][&amp;&apos;&gt;&lt;&quot;]</r>";

  CharData storage;
  CharData_Init(&storage);

  XML_Parser parser = XML_ParserCreate(NULL);
  XML_SetUserData(parser, &storage);
  XML_SetStartElementHandler(parser, accumulate_start_element);
  XML_SetExternalEntityRefHandler(parser,
                                  external_entity_failer__if_not_xml_ge);
  XML_SetEntityDeclHandler(parser, accumulate_entity_decl);
  XML_SetCharacterDataHandler(parser, accumulate_characters);

  if (XML_Parse_SINGLE_BYTES(parser, doc, (int)strlen(doc), XML_TRUE)
      != XML_STATUS_OK) {
    xml_failure(parser);
  }

  XML_ParserFree(parser);

  CharData_CheckXMLChars(&storage,
  /* clang-format off */
#if XML_GE == 1
                         XCS("e1=v1\n")
                         XCS("e2=(null)\n")
                         XCS("(r(a1=[v1]))\n")
                         XCS("[v1][][&'><\"]")
#else
                         XCS("e1=&amp;e1;\n")
                         XCS("e2=(null)\n")
                         XCS("(r(a1=[&e1;]))\n")
                         XCS("[&e1;][&e2;][&'><\"]")
#endif
  );
  /* clang-format on */
}
END_TEST

static void XMLCALL
resumable_stopping_character_handler(void *userData, const XML_Char *s,
                                     int len) {
  UNUSED_P(s);
  UNUSED_P(len);
  XML_Parser parser = (XML_Parser)userData;
  XML_StopParser(parser, XML_TRUE);
}

// NOTE: This test needs active LeakSanitizer to be of actual use
START_TEST(test_misc_char_handler_stop_without_leak) {
  const char *const data
      = "<!DOCTYPE t1[<!ENTITY e1 'angle<'><!ENTITY e2 '&e1;'>]><t1>&e2;";
  XML_Parser parser = XML_ParserCreate(NULL);
  assert_true(parser != NULL);
  XML_SetUserData(parser, parser);
  XML_SetCharacterDataHandler(parser, resumable_stopping_character_handler);
  XML_Parse_SINGLE_BYTES(parser, data, (int)strlen(data), XML_FALSE);
  XML_ParserFree(parser);
}
END_TEST

START_TEST(test_misc_resumeparser_not_crashing) {
  XML_Parser parser = XML_ParserCreate(NULL);
  XML_GetBuffer(parser, 1);
  XML_StopParser(parser, /*resumable=*/XML_TRUE);
  XML_ResumeParser(parser); // could crash here, previously
  XML_ParserFree(parser);
}
END_TEST

START_TEST(test_misc_stopparser_rejects_unstarted_parser) {
  const XML_Bool cases[] = {XML_TRUE, XML_FALSE};
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    const XML_Bool resumable = cases[i];
    XML_Parser parser = XML_ParserCreate(NULL);
    assert_true(XML_GetErrorCode(parser) == XML_ERROR_NONE);
    assert_true(XML_StopParser(parser, resumable) == XML_STATUS_ERROR);
    assert_true(XML_GetErrorCode(parser) == XML_ERROR_NOT_STARTED);
    XML_ParserFree(parser);
  }
}
END_TEST

static void *
nonzero_filling_malloc(size_t size) {
  void *const ptr = malloc(size);
  if (ptr != NULL)
    memset(ptr, 0xA5, size);
  return ptr;
}

START_TEST(test_misc_parsing_status_of_unstarted_parser) {
  XML_Memory_Handling_Suite memsuite = {nonzero_filling_malloc, realloc, free};
  XML_Parser parser = XML_ParserCreate_MM(NULL, &memsuite, NULL);
  assert_true(parser != NULL);
  XML_ParsingStatus status = {.parsing = XML_PARSING, .finalBuffer = XML_TRUE};
  XML_GetParsingStatus(parser, &status);
  assert_true(status.parsing == XML_INITIALIZED);
  assert_true(status.finalBuffer == XML_FALSE);
  XML_ParserFree(parser);
}
END_TEST

START_TEST(test_misc_id_attribute_index_of_unstarted_parser) {
  XML_Memory_Handling_Suite memsuite = {nonzero_filling_malloc, realloc, free};
  XML_Parser parser = XML_ParserCreate_MM(NULL, &memsuite, NULL);
  assert_true(parser != NULL);
  assert_true(XML_GetIdAttributeIndex(parser) == -1);
  XML_ParserFree(parser);
}
END_TEST

/* Adaptation of accumulate_characters that takes ExtHdlrData input to work with
 * test_renter_loop_finite_content below */
void XMLCALL
accumulate_characters_ext_handler(void *userData, const XML_Char *s, int len) {
  ExtHdlrData *const test_data = (ExtHdlrData *)userData;
  CharData_AppendXMLChars(test_data->storage, s, len);
}

/* Test that internalEntityProcessor does not re-enter forever;
 * based on files tests/xmlconf/xmltest/valid/ext-sa/012.{xml,ent} */
START_TEST(test_renter_loop_finite_content) {
  CharData storage;
  CharData_Init(&storage);
  const char *const text = "<!DOCTYPE doc [\n"
                           "<!ENTITY e1 '&e2;'>\n"
                           "<!ENTITY e2 '&e3;'>\n"
                           "<!ENTITY e3 SYSTEM '012.ent'>\n"
                           "<!ENTITY e4 '&e5;'>\n"
                           "<!ENTITY e5 '(e5)'>\n"
                           "<!ELEMENT doc (#PCDATA)>\n"
                           "]>\n"
                           "<doc>&e1;</doc>\n";
  ExtHdlrData test_data = {"&e4;\n", external_entity_null_loader, &storage};
  const XML_Char *const expected = XCS("(e5)\n");

  XML_Parser parser = XML_ParserCreate(NULL);
  assert_true(parser != NULL);
  XML_SetUserData(parser, &test_data);
  XML_SetExternalEntityRefHandler(parser, external_entity_oneshot_loader);
  XML_SetCharacterDataHandler(parser, accumulate_characters_ext_handler);
  if (XML_Parse_SINGLE_BYTES(parser, text, (int)strlen(text), XML_TRUE)
      == XML_STATUS_ERROR)
    xml_failure(parser);

  CharData_CheckXMLChars(&storage, expected);
  XML_ParserFree(parser);
}
END_TEST

// Inspired by function XML_OriginalString of Perl's XML::Parser
static char *
dup_original_string(XML_Parser parser) {
  const uint64_t byte_count = XML_GetCurrentByteCount64(parser);

  int64_t offset64 = -1;
  uint64_t size64 = UINT64_MAX;

  const char *const context64
      = XML_GetInputContext64(parser, &offset64, &size64);

#if XML_CONTEXT_BYTES > 0
  assert_true(context64 != NULL);
  assert_true(offset64 != -1);
  assert_true(size64 != UINT64_MAX);

  return portable_strndup(context64 + offset64, byte_count);
#else
  UNUSED_P(byte_count);
  assert_true(context64 == NULL);
  return NULL;
#endif
}

static void
on_characters_issue_980(void *userData, const XML_Char *s, int len) {
  (void)s;
  (void)len;
  XML_Parser parser = (XML_Parser)userData;

  char *const original_string = dup_original_string(parser);

#if XML_CONTEXT_BYTES > 0
  assert_true(original_string != NULL);
  assert_true(strcmp(original_string, "&draft.day;") == 0);
  free(original_string);
#else
  assert_true(original_string == NULL);
#endif
}

START_TEST(test_misc_expected_event_ptr_issue_980) {
  // NOTE: This is a tiny subset of sample "REC-xml-19980210.xml"
  //       from Perl's XML::Parser
  const char *const doc = "<!DOCTYPE day [\n"
                          "  <!ENTITY draft.day '10'>\n"
                          "]>\n"
                          "<day>&draft.day;</day>\n";

  XML_Parser parser = XML_ParserCreate(NULL);
  XML_SetUserData(parser, parser);
  XML_SetCharacterDataHandler(parser, on_characters_issue_980);

  assert_true(XML_Parse_SINGLE_BYTES(parser, doc, (int)strlen(doc),
                                     /*isFinal=*/XML_TRUE)
              == XML_STATUS_OK);

  XML_ParserFree(parser);
}
END_TEST

START_TEST(test_misc_sync_entity_tolerated) {
  const char *const doc = "<!DOCTYPE t0 [\n"
                          "   <!ENTITY a '<t1></t1>'>\n"
                          "   <!ENTITY b '<t2>two</t2>'>\n"
                          "   <!ENTITY c '<t3>three<t4>four</t4>three</t3>'>\n"
                          "   <!ENTITY d '<t5>&b;</t5>'>\n"
                          "]>\n"
                          "<t0>&a;&b;&c;&d;</t0>\n";
  XML_Parser parser = XML_ParserCreate(NULL);

  assert_true(XML_Parse_SINGLE_BYTES(parser, doc, (int)strlen(doc),
                                     /*isFinal=*/XML_TRUE)
              == XML_STATUS_OK);

  XML_ParserFree(parser);
}
END_TEST

START_TEST(test_misc_async_entity_rejected) {
  struct test_case {
    const char *doc;
    enum XML_Status expectedStatusNoGE;
    enum XML_Error expectedErrorNoGE;
    uint64_t expectedErrorLine;
    uint16_t expectedErrorColumn;
  };
  const struct test_case cases[] = {
      // Opened by one entity, closed by another
      {"<!DOCTYPE t0 [\n"
       "   <!ENTITY open '<t1>'>\n"
       "   <!ENTITY close '</t1>'>\n"
       "]>\n"
       "<t0>&open;&close;</t0>\n",
       XML_STATUS_OK, XML_ERROR_NONE, 5, 4},
      // Opened by tag, closed by entity (non-root case)
      {"<!DOCTYPE t0 [\n"
       "  <!ENTITY g0 ''>\n"
       "  <!ENTITY g1 '&g0;</t1>'>\n"
       "]>\n"
       "<t0><t1>&g1;</t0>\n",
       XML_STATUS_ERROR, XML_ERROR_TAG_MISMATCH, 5, 8},
      // Opened by tag, closed by entity (root case)
      {"<!DOCTYPE t0 [\n"
       "  <!ENTITY g0 ''>\n"
       "  <!ENTITY g1 '&g0;</t0>'>\n"
       "]>\n"
       "<t0>&g1;\n",
       XML_STATUS_ERROR, XML_ERROR_NO_ELEMENTS, 5, 4},
      // Opened by entity, closed by tag <-- regression from 2.7.0
      {"<!DOCTYPE t0 [\n"
       "  <!ENTITY g0 ''>\n"
       "  <!ENTITY g1 '<t1>&g0;'>\n"
       "]>\n"
       "<t0>&g1;</t1></t0>\n",
       XML_STATUS_ERROR, XML_ERROR_TAG_MISMATCH, 5, 4},
      // Opened by tag, closed by entity; then the other way around
      {"<!DOCTYPE t0 [\n"
       "  <!ENTITY open '<t1>'>\n"
       "  <!ENTITY close '</t1>'>\n"
       "]>\n"
       "<t0><t1>&close;&open;</t1></t0>\n",
       XML_STATUS_OK, XML_ERROR_NONE, 5, 8},
  };

  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    const struct test_case testCase = cases[i];
    set_subtest("cases[%d]", (int)i);

    const char *const doc = testCase.doc;
#if XML_GE == 1
    const enum XML_Status expectedStatus = XML_STATUS_ERROR;
    const enum XML_Error expectedError = XML_ERROR_ASYNC_ENTITY;
#else
    const enum XML_Status expectedStatus = testCase.expectedStatusNoGE;
    const enum XML_Error expectedError = testCase.expectedErrorNoGE;
#endif

    XML_Parser parser = XML_ParserCreate(NULL);
    assert_true(XML_Parse_SINGLE_BYTES(parser, doc, (int)strlen(doc),
                                       /*isFinal=*/XML_TRUE)
                == expectedStatus);
    assert_true(XML_GetErrorCode(parser) == expectedError);
#if XML_GE == 1
    assert_true(XML_GetCurrentLineNumber64(parser)
                == testCase.expectedErrorLine);
    assert_true(XML_GetCurrentColumnNumber64(parser)
                == testCase.expectedErrorColumn);
#endif
    XML_ParserFree(parser);
  }
}
END_TEST

START_TEST(test_misc_no_infinite_loop_issue_1161) {
  XML_Parser parser = XML_ParserCreate(NULL);

  const char *text = "<!DOCTYPE d SYSTEM 'secondary.txt'>";

  struct ExtOption options[] = {
      {XCS("secondary.txt"),
       "<!ENTITY % p SYSTEM 'tertiary.txt'><!ENTITY g '%p;'>"},
      {XCS("tertiary.txt"), "<?xml version='1.0'?><a"},
      {NULL, NULL},
  };

  XML_SetUserData(parser, options);
  XML_SetParamEntityParsing(parser, XML_PARAM_ENTITY_PARSING_ALWAYS);
  XML_SetExternalEntityRefHandler(parser, external_entity_optioner);

  assert_true(XML_Parse_SINGLE_BYTES(parser, text, (int)strlen(text), XML_TRUE)
              == XML_STATUS_ERROR);

#if defined(XML_DTD)
  assert_true(XML_GetErrorCode(parser) == XML_ERROR_EXTERNAL_ENTITY_HANDLING);
#else
  assert_true(XML_GetErrorCode(parser) == XML_ERROR_NO_ELEMENTS);
#endif

  XML_ParserFree(parser);
}
END_TEST

START_TEST(test_misc_calls_forbidden_from_handlers) {
  const char *const doc = "<doc>Hello world!</doc>";

  XML_Parser parser = XML_ParserCreate(NULL);
  XML_UseParserAsHandlerArg(parser);
  XML_SetCharacterDataHandler(parser, forbidden_calls_character_handler);

  assert_true(XML_Parse(parser, doc, (int)strlen(doc), /*isFinal=*/XML_TRUE)
              == XML_STATUS_OK);

  XML_ParserFree(parser);
}
END_TEST

START_TEST(test_misc_resume_parser_forbidden_from_handler) {
  const char *const doc = "<doc>Hello world!</doc>";

  XML_Parser parser = XML_ParserCreate(NULL);
  ResumeFromHandlerData data = {parser, 0};
  XML_SetUserData(parser, &data);
  XML_SetCharacterDataHandler(parser, suspend_then_resume_character_handler);

  // The handler suspends the parser, so the top-level parse reports suspension
  // rather than completion.  The handler also asserts that resuming from inside
  // itself is rejected.
  assert_true(XML_Parse(parser, doc, (int)strlen(doc), /*isFinal=*/XML_TRUE)
              == XML_STATUS_SUSPENDED);
  assert_true(data.callCount == 1);

  XML_ParserFree(parser);
}
END_TEST

typedef struct {
  XML_Parser parser;
  int converterCallCount;
  int releaseCallCount;
} EncodingCallbackData;

static int XMLCALL
reentrant_encoding_converter(void *userData, const char *s) {
  EncodingCallbackData *const data = userData;
  UNUSED_P(s);
  data->converterCallCount++;
  forbidden_calls_character_handler(data->parser, NULL, 0);
  return 'A';
}

static void XMLCALL
reentrant_encoding_release(void *userData) {
  EncodingCallbackData *const data = userData;
  data->releaseCallCount++;
  forbidden_calls_character_handler(data->parser, NULL, 0);
}

static int XMLCALL
reentrant_encoding_handler(void *userData, const XML_Char *name,
                           XML_Encoding *info) {
  EncodingCallbackData *const data = userData;
  UNUSED_P(name);

  for (int i = 0; i < 256; i++)
    info->map[i] = i;
  info->map[0x80] = -2; // Route byte 0x80 through the custom converter.
  info->data = data;
  info->convert = reentrant_encoding_converter;
  info->release = reentrant_encoding_release;
  return XML_STATUS_OK;
}

START_TEST(test_misc_unknown_encoding_callbacks_protected) {
  const char *const doc
      = "<?xml version='1.0' encoding='reentrant-conv'?><doc>\x80\x80</doc>";
  XML_Parser parser = XML_ParserCreate(NULL);
  EncodingCallbackData data = {parser, 0, 0};
  XML_SetUnknownEncodingHandler(parser, reentrant_encoding_handler, &data);

  assert_true(XML_Parse(parser, doc, (int)strlen(doc), /*isFinal=*/XML_TRUE)
              == XML_STATUS_OK);
  assert_true(data.converterCallCount > 0);
  assert_true(data.releaseCallCount == 0); // Released by XML_ParserFree below.

  XML_ParserFree(parser);
  assert_true(data.releaseCallCount == 1);
}
END_TEST

typedef struct {
  XML_Parser parser;
  int releaseCallCount;
  uint64_t lineAtRelease;
} EncodingReleaseData;

static void XMLCALL
position_reading_encoding_release(void *userData) {
  EncodingReleaseData *const data = userData;
  data->releaseCallCount++;
  data->lineAtRelease = XML_GetCurrentLineNumber64(data->parser);
}

static int XMLCALL
position_reading_encoding_handler(void *userData, const XML_Char *name,
                                  XML_Encoding *info) {
  UNUSED_P(name);

  for (int i = 0; i < 256; i++)
    info->map[i] = i;
  info->data = userData;
  info->convert = NULL;
  info->release = position_reading_encoding_release;
  return XML_STATUS_OK;
}

static void
run_unknown_encoding_release_getter_test(bool resetParser) {
  const char *const doc = "<?xml version='1.0' encoding='release-order'?>\n"
                          "<root>\n"
                          "  <unclosed>\n"
                          "</root>\n";
  XML_Parser parser = XML_ParserCreate(NULL);
  EncodingReleaseData data = {parser, 0, 0};

  assert_true(parser != NULL);
  XML_SetUnknownEncodingHandler(parser, position_reading_encoding_handler,
                                &data);
  assert_true(XML_Parse(parser, doc, (int)strlen(doc), /*isFinal=*/XML_TRUE)
              == XML_STATUS_ERROR);
  assert_true(XML_GetErrorCode(parser) == XML_ERROR_TAG_MISMATCH);

  if (resetParser)
    assert_true(XML_ParserReset(parser, NULL) == XML_TRUE);
  XML_ParserFree(parser);

  assert_true(data.releaseCallCount == 1);
  assert_true(data.lineAtRelease == 4);
}

START_TEST(test_misc_unknown_encoding_release_getter_parser_free) {
  run_unknown_encoding_release_getter_test(false);
}
END_TEST

START_TEST(test_misc_unknown_encoding_release_getter_parser_reset) {
  run_unknown_encoding_release_getter_test(true);
}
END_TEST

struct DecoderInfo {
  size_t docLen;
  const char *buffer;
};

static int
decodeUnknownEncoding(void *data, const char *s) {
  struct DecoderInfo *const info = data;
  assert_true(info != NULL);

  // Determine the sequence length in accordence with encoding map
  const unsigned char lead = (unsigned char)s[0];
  const int length = (lead == 0xC3) ? 2 : ((lead == 0xA9) ? 4 : 1);

  const size_t offset = s - info->buffer;
  assert_true(offset + length <= info->docLen); // or we would overread

  if (lead == 0xC3 && (unsigned char)s[1] == 0xA9)
    return 0x49;

  return -1;
}

static int
unknown_encoding_handler(void *data, const XML_Char *name, XML_Encoding *info) {
  XML_Char *const expectedEncodingName = xcsdup_str("x-q5");
  assert_true(expectedEncodingName != NULL);
  assert_true(xcscmp(name, expectedEncodingName) == 0);
  free(expectedEncodingName);

  for (int i = 0; i < 256; i++)
    info->map[i] = (i < 128) ? i : -1;

  info->map[0xC3] = -2;
  info->map[0xA9] = -4;

  info->convert = decodeUnknownEncoding;
  info->data = data;
  info->release = NULL;

  return XML_STATUS_OK;
}

START_TEST(test_misc_unknown_encoding_no_source_overread) {
  const char *const doc = "<?xml \xC3\xA9?>";
  const size_t docLen = strlen(doc);

  XML_Char *const encodingName = xcsdup_str("x-q5");
  assert_true(encodingName != NULL);

  XML_Parser parser = XML_ParserCreate(encodingName);

  char *const buffer = XML_GetBuffer64(parser, docLen);
  assert_true(buffer != NULL);
  memcpy(buffer, doc, docLen);

  struct DecoderInfo info = {docLen, buffer};
  XML_SetUnknownEncodingHandler(parser, unknown_encoding_handler, &info);

  assert_true(XML_ParseBuffer(parser, docLen, /*isFinal=*/XML_TRUE)
              == XML_STATUS_ERROR);

  XML_ParserFree(parser);
  free(encodingName);
}
END_TEST

// General attack payload idea by Jason Kratzer of Mozilla
START_TEST(test_misc_low_surrogate_mozilla_bug_2053153) {
  const char doc_before[] = "<\0!\0D\0O\0C\0T\0Y\0P\0E\0 \0d\0 \0[\0\n\0"
                            " \0 \0<\0!\0E\0N\0T\0I\0T\0Y\0 \0e\0 \0'\0";
  const char doc_after[] = "'\0>\0\n\0]\0>\0\n\0"
                           "<\0r\0 \0a\0=\0'\0&\0e\0;\0'\0/\0>\0\n\0";

  for (size_t i = 1021; i <= 1025; i++) {
    set_subtest("[%d]", (int)i);

    XML_Parser parser = XML_ParserCreate(NULL);

    assert_true(XML_Parse_SINGLE_BYTES(parser, doc_before,
                                       (int)sizeof(doc_before) - 1,
                                       /*isFinal=*/XML_FALSE));

    for (size_t j = 0; j < i; j++) {
      assert_true(
          XML_Parse_SINGLE_BYTES(parser, "a\\0", 2, /*isFinal=*/XML_FALSE));
    }

    // Thinking Python, this is:
    // ''.join([f'\\x{e:02x}' for e in '😀'.encode('UTF-16-LE')])
    assert_true(XML_Parse_SINGLE_BYTES(parser, "\x3d\xd8\x00\xde", 4,
                                       /*isFinal=*/XML_FALSE));

    assert_true(XML_Parse_SINGLE_BYTES(
        parser, doc_after, (int)sizeof(doc_after) - 1, /*isFinal=*/XML_TRUE));

    XML_ParserFree(parser);
  }
}
END_TEST

START_TEST(test_misc_input_2gb) {
  XML_Parser parser;
  const char *const doc = "<?xml version='1.0'?><doc/>";
  unsigned long long offset = 0;
  char buf[4096];

  if (g_chunkSize != 0) {
    return; // this test is slow, and doesn't use XML_Parse_SINGLE_BYTES().
  }

  memset(buf, ' ', sizeof(buf));

  parser = XML_ParserCreate(NULL);

  assert_true(XML_Parse(parser, doc, (int)strlen(doc), XML_FALSE)
              == XML_STATUS_OK);
  offset += strlen(doc);

  while (offset < 2ULL * 1024 * 1024 * 1024) {
    assert_true(XML_Parse(parser, buf, sizeof(buf), XML_FALSE)
                == XML_STATUS_OK);
    offset += sizeof(buf);
  }

  assert_true(XML_Parse(parser, NULL, 0, XML_TRUE) == XML_STATUS_OK);

  XML_ParserFree(parser);
}
END_TEST

static void
dummy_start_doctype(void *userData, const XML_Char *name,
                    const XML_Char *systemId, const XML_Char *publicId,
                    int has_internal_subset) {
  UNUSED_P(userData);
  UNUSED_P(name);
  UNUSED_P(systemId);
  UNUSED_P(publicId);
  UNUSED_P(has_internal_subset);
}

static int
reset_start_doctype_decl_handler_not_standalone(void *userData) {
  XML_Parser parser = userData;
  XML_SetStartDoctypeDeclHandler(parser, NULL);
  return XML_STATUS_OK;
}

START_TEST(test_misc_start_doctype_decl_handler_reset) {
  // Speed up the test, chunk size expected to not matter in this test
  if (g_chunkSize != 0)
    return;

  const char *const doc = "<!DOCTYPE r SYSTEM \"s\"><r/>";

  XML_Parser parser = XML_ParserCreate(NULL);

  XML_SetUserData(parser, parser);
  XML_SetStartDoctypeDeclHandler(parser, dummy_start_doctype);
  XML_SetNotStandaloneHandler(parser,
                              reset_start_doctype_decl_handler_not_standalone);

  assert_true(XML_Parse_SINGLE_BYTES(parser, doc, (int)strlen(doc),
                                     /*isFinal=*/XML_TRUE)
              == XML_STATUS_OK);

  XML_ParserFree(parser);
}
END_TEST

START_TEST(test_misc_storeatts_attssize_allocation) {
  // Speed up the test, chunk size expected to not matter in this test
  if (g_chunkSize != 0)
    return;

  // NOTE: This has 17 attributes defined because `INIT_ATTS_SIZE` is 16.
  //       Array size is calculated as
  //         parser->m_attsSize = n + nDefaultAtts + INIT_ATTS_SIZE
  //       when I expected it would have needed to be
  //         parser->m_attsSize = n + 2 * nDefaultAtts + INIT_ATTS_SIZE .
  //       Please see the in-code comments in `storeAtts` for the black magic
  //       that makes it work nonetheless. The same memory is used as an array
  //       of `ATTRIBUTE` elements first, and then as an array of `XML_Char *`
  //       elements after.
  const char *const doc = "<!DOCTYPE doc [\n"
                          "  <!ELEMENT doc EMPTY>\n"
                          "  <!ATTLIST doc\n"
                          "              a01 CDATA '01'\n"
                          "              a02 CDATA '02'\n"
                          "              a03 CDATA '03'\n"
                          "              a04 CDATA '04'\n"
                          "              a05 CDATA '05'\n"
                          "              a06 CDATA '06'\n"
                          "              a07 CDATA '07'\n"
                          "              a08 CDATA '08'\n"
                          "              a09 CDATA '09'\n"
                          "              a10 CDATA '10'\n"
                          "              a11 CDATA '11'\n"
                          "              a12 CDATA '12'\n"
                          "              a13 CDATA '13'\n"
                          "              a14 CDATA '14'\n"
                          "              a15 CDATA '15'\n"
                          "              a16 CDATA '16'\n"
                          "              a17 CDATA '17'\n"
                          "  >\n"
                          "]>\n"
                          "<doc/>\n";

  init_dummy_handlers();

  XML_Parser parser = XML_ParserCreate(NULL);
  XML_SetStartElementHandler(
      parser, dummy_start_element); // i.e. ask for calling `storeAtts`
  assert_true(XML_Parse_SINGLE_BYTES(parser, doc, (int)strlen(doc),
                                     /*isFinal=*/XML_TRUE));
  XML_ParserFree(parser);

  assert_true(get_dummy_handler_flags() == DUMMY_START_ELEMENT_HANDLER_FLAG);
}
END_TEST

static void
comparingPiHandler(void *userData, const XML_Char *target,
                   const XML_Char *data) {
  UNUSED_P(userData);

  XML_Char *const literalTarget = xcsdup_str("target");
  XML_Char *const literalData = xcsdup_str("data");
  assert_true(literalTarget != NULL);
  assert_true(literalData != NULL);

  assert_true(xcscmp(target, literalTarget) == 0);
  assert_true(xcscmp(data, literalData) == 0);

  free(literalTarget);
  free(literalData);
}

static int XMLCALL
piParsingExternalEntityHandler(XML_Parser parent, const XML_Char *context,
                               const XML_Char *base, const XML_Char *systemId,
                               const XML_Char *publicId) {
  UNUSED_P(base);
  UNUSED_P(systemId);
  UNUSED_P(publicId);

  const char *const doc = "<?target data?>";

  XML_Parser subParser = XML_ExternalEntityParserCreate(parent, context, NULL);
  assert_true(subParser != NULL);

  // NOTE: Related test "test_empty_ext_param_entity_in_value" could be of
  // interest
  assert_true(XML_Parse_SINGLE_BYTES(subParser, "", 0, /*isFinal=*/XML_FALSE)
              == XML_STATUS_OK);
  assert_true(XML_Parse_SINGLE_BYTES(subParser, doc, (int)strlen(doc),
                                     /*isFinal=*/XML_TRUE)
              == XML_STATUS_OK);

  XML_ParserFree(subParser);

  return XML_STATUS_OK;
}

START_TEST(test_misc_empty_nonfinal_subparser_parse) {
  const char *const doc = "<!DOCTYPE root [\n"
                          "  <!ENTITY ext SYSTEM 'external.dtd'>\n"
                          "]>\n"
                          "<root>&ext;</root>\n";

  XML_Parser parser = XML_ParserCreate(NULL);
  assert_true(parser != NULL);

  XML_SetProcessingInstructionHandler(parser, comparingPiHandler);
  XML_SetExternalEntityRefHandler(parser, piParsingExternalEntityHandler);

  assert_true(XML_Parse_SINGLE_BYTES(parser, doc, (int)strlen(doc),
                                     /*isFinal=*/XML_TRUE));

  XML_ParserFree(parser);
}
END_TEST

START_TEST(test_misc_getinputcontext_from_handlers_only) {
  // Speed up the test, chunk size expected to not matter in this test
  if (g_chunkSize != 0)
    return;

  XML_Parser parser = XML_ParserCreate(NULL);

  // The idea behind the document is that it triggers code…
  //   parser->m_eventPtr = encodingName;
  //   return XML_ERROR_INCORRECT_ENCODING;
  // …so that `XML_GetInputContext64` has a chance to do actual work.
  const char *const doc = "<?xml version='1.0' encoding='utf-16'?><doc/>";

  int64_t offset = 123;
  uint64_t size = 456;
  assert_true(XML_Parse_SINGLE_BYTES(parser, doc, (int)strlen(doc),
                                     /*isFinal=*/XML_TRUE)
              == XML_STATUS_ERROR);
  assert_true(XML_GetErrorCode(parser) == XML_ERROR_INCORRECT_ENCODING);

  assert_true(XML_GetInputContext64(parser, &offset, &size) == NULL);

  assert_true(offset == 123); // i.e. unchanged
  assert_true(size == 456);   // i.e. unchanged

  XML_ParserFree(parser);
}
END_TEST

static bool
strict_aliasing_issues(int *x, long *y) {
  assert_true(x != NULL);                    // self-test
  assert_true(y != NULL);                    // self-test
  assert_true((uintptr_t)x == (uintptr_t)y); // self-test
  *x = 1;
  *y = 0; // may be optimized out with strict aliasing active
  return *x != 0;
}

// This tries to detect `-O2/-O3/-Os` without `-fno-strict-aliasing`.
// Expat should be compiled with `-fno-strict-aliasing`.
// The fact that GCC does not detect the violation in this test despite
// `-fstrict-aliasing -Wstrict-aliasing=3` (in CI) proves the point.
START_TEST(test_misc_no_proven_strict_aliasing) {
  // Speed up the test (because it does no parsing)
  if (g_chunkSize != 0
#if defined(XML_TESTING)
      || g_reparseDeferralEnabledDefault
#endif
  )
    return;

  long l = 1;
  assert_true(! strict_aliasing_issues((int *)&l, &l));
}
END_TEST

struct XmlDeclTestCase {
  const char *externalDoc;
  const enum XML_Error expectedError;
  unsigned handlerCallCount;
  XML_Parser subParser;
};

static void
onXmlDeclaration(void *userData, const XML_Char *version,
                 const XML_Char *encoding, int standalone) {
  UNUSED_P(version);
  UNUSED_P(encoding);
  UNUSED_P(standalone);
  struct XmlDeclTestCase *const testCase = userData;
  testCase->handlerCallCount++;
  XML_StopParser(testCase->subParser, /*resumable=*/XML_TRUE);
}

START_TEST(test_misc_xml_declaration_handler_suspension) {
  if (g_chunkSize != 0)
    return; // because the test uses suspension

  struct XmlDeclTestCase testCases[] = {
      {"<?xml encoding='utf-8'?><?xml encoding='utf-8'?><e/>",
       XML_ERROR_MISPLACED_XML_PI, 0, NULL},
      {"<?xml encoding='utf-8'?><e/>", XML_ERROR_NONE, 0, NULL},
  };

  for (size_t i = 0; i < sizeof(testCases) / sizeof(testCases[0]); i++) {
    struct XmlDeclTestCase *const testCase = testCases + i;
    enum XML_Status expectedStatus
        = ((testCase->expectedError == XML_ERROR_NONE) ? XML_STATUS_OK
                                                       : XML_STATUS_ERROR);
    XML_Parser parentParser = XML_ParserCreate(NULL); // not really used
    const XML_Char context[] = {'\0'};

    XML_Parser subParser
        = XML_ExternalEntityParserCreate(parentParser, context, NULL);
    XML_SetUserData(subParser, testCase);
    XML_SetXmlDeclHandler(subParser, onXmlDeclaration);
    testCase->subParser = subParser;

    enum XML_Status status = XML_Parse64_SINGLE_BYTES(
        subParser, testCase->externalDoc, strlen(testCase->externalDoc),
        /*isFinal=*/XML_TRUE);
    while (status == XML_STATUS_SUSPENDED) {
      status = XML_ResumeParser(subParser);
    }

    assert_true(testCase->handlerCallCount == 1);
    assert_true(status == expectedStatus);
    assert_true(XML_GetErrorCode(subParser) == testCase->expectedError);

    XML_ParserFree(subParser);
    XML_ParserFree(parentParser);
  }
}
END_TEST

START_TEST(test_misc_cdata_entity_suspend_wellformed) {
  if (g_chunkSize != 0)
    return; // because the test uses suspension

  const char *const doc
      = "<!DOCTYPE doc [\n"
        "  <!ENTITY ge 'a<![CDATA[bZ]]>c<![CDATA[d]]>e<![CDATA[fZ]]>g'>\n"
        "]>\n"
        "<doc>&ge;</doc>\n";

  XML_Parser parser = XML_ParserCreate(NULL);

  CharData storage;
  CharData_Init(&storage);
  ParserPlusStorage parserPlusStorage = {parser, &storage};
  XML_SetUserData(parser, &parserPlusStorage);

  XML_SetCharacterDataHandler(parser, accumulate_char_data_and_suspend);

  enum XML_Status status
      = XML_Parse(parser, doc, strlen(doc), /*isFinal*/ XML_TRUE);
  while (status == XML_STATUS_SUSPENDED) {
    status = XML_ResumeParser(parser);
  }

  assert_true(status == XML_STATUS_OK);

#if XML_GE == 1
  const char *const expectedAscii = "abZcdefZg";
#else
  const char *const expectedAscii = "&ge;";
#endif
  XML_Char *const expected = xcsdup_str(expectedAscii);
  assert_true(expected != NULL);

  CharData_CheckXMLChars(&storage, expected);

  free(expected);
  XML_ParserFree(parser);
}
END_TEST

// Idea for this test by Luis Arancibia
START_TEST(test_misc_cdata_entity_suspend_malformed) {
  if (g_chunkSize != 0)
    return; // because the test uses suspension

  const char *const doc = "<!DOCTYPE doc [\n"
                          "  <!ENTITY ge 'a<![CDATA[bZ'>\n"
                          "]>\n"
                          "<doc>&ge;</doc>\n";

  XML_Parser parser = XML_ParserCreate(NULL);

  CharData storage;
  CharData_Init(&storage);
  ParserPlusStorage parserPlusStorage = {parser, &storage};
  XML_SetUserData(parser, &parserPlusStorage);

  XML_SetCharacterDataHandler(parser, accumulate_char_data_and_suspend);

  enum XML_Status status
      = XML_Parse(parser, doc, strlen(doc), /*isFinal*/ XML_TRUE);
  while (status == XML_STATUS_SUSPENDED) {
    status = XML_ResumeParser(parser);
  }

#if XML_GE == 1
  assert_true(status == XML_STATUS_ERROR);
  assert_true(XML_GetErrorCode(parser) == XML_ERROR_UNCLOSED_CDATA_SECTION);
  const char *const expectedAscii = "abZ";
#else
  assert_true(status == XML_STATUS_OK);
  const char *const expectedAscii = "&ge;";
#endif
  XML_Char *const expected = xcsdup_str(expectedAscii);
  assert_true(expected != NULL);

  CharData_CheckXMLChars(&storage, expected);

  free(expected);
  XML_ParserFree(parser);
}
END_TEST

START_TEST(test_misc_hash_salt_refused_after_parsing_finished) {
  // The test does its own complete parse, so a single run
  // (with `g_chunkSize == 0`) is enough
  if (g_chunkSize != 0)
    return;

  const uint8_t entropy[16] = {1};
  const char *const doc = "<doc/>";

  XML_Parser parser = XML_ParserCreate(NULL);
  assert_true(parser != NULL);

  assert_true(XML_SetHashSalt16Bytes(parser, entropy) == XML_TRUE);
#if defined(XML_TESTING)
  assert_true(xmlSetHashSalt(parser, 123) == 1);
#endif

  assert_true(XML_Parse(parser, doc, (int)strlen(doc), XML_TRUE)
              == XML_STATUS_OK);

  XML_ParsingStatus parsingStatus;
  XML_GetParsingStatus(parser, &parsingStatus);
  assert_true(parsingStatus.parsing == XML_FINISHED);

  assert_true(XML_SetHashSalt16Bytes(parser, entropy) == XML_FALSE);
#if defined(XML_TESTING)
  assert_true(xmlSetHashSalt(parser, 123) == 0);
#endif

  XML_ParserFree(parser);
}
END_TEST

START_TEST(test_misc_reset_parent_with_subparsers) {
  // Speed up the test because it does no parsing
  if (g_chunkSize != 0
#if defined(XML_TESTING)
      || g_reparseDeferralEnabledDefault
#endif
  )
    return;

  XML_Parser p1 = XML_ParserCreate(NULL);
  assert_true(p1 != NULL);

  // No subparsers: reset should succeed
  assert_true(XML_ParserReset(p1, NULL) == XML_TRUE);

  const XML_Char context[] = {'\0'};

  XML_Parser p2 = XML_ExternalEntityParserCreate(p1, context, NULL);
  assert_true(p2 != NULL);
  XML_Parser p3 = XML_ExternalEntityParserCreate(p2, context, NULL);
  assert_true(p3 != NULL);

  // Now with subparsers reset should fail
  assert_true(XML_ParserReset(p1, NULL) == XML_FALSE + 0);
  XML_ParserFree(p3);
  assert_true(XML_ParserReset(p1, NULL) == XML_FALSE + 0 + 0);
  XML_ParserFree(p2);

  // All subparsers freed: reset should succeed
  assert_true(XML_ParserReset(p1, NULL) == XML_TRUE);

  XML_ParserFree(p1);
}
END_TEST

START_TEST(test_misc_free_parent_with_subparsers) {
  // Speed up the test because it does no parsing
  if (g_chunkSize != 0
#if defined(XML_TESTING)
      || g_reparseDeferralEnabledDefault
#endif
  )
    return;

  XML_Parser p1 = XML_ParserCreate(NULL);
  assert_true(p1 != NULL);

  const XML_Char context[] = {'\0'};

  XML_Parser p12 = XML_ExternalEntityParserCreate(p1, context, NULL);
  assert_true(p12 != NULL);

  XML_Parser p13 = XML_ExternalEntityParserCreate(p1, context, NULL);
  assert_true(p13 != NULL);

  // NOTE: The first two calls to `XML_ParserFree(p1);` are forbidden use of
  //       the API. `XML_ParserFree` now detects that there are still subparsers
  //       around and refuses to free.
  XML_ParserFree(p1);  // forbidden, does not free, still has subparsers
  XML_ParserFree(p12); // actually frees, never had any subparsers
  XML_ParserFree(p1);  // forbidden, does not free, still has subparsers
  XML_ParserFree(p13); // actually frees, never had any subparsers
  XML_ParserFree(p1);  // actually frees, has no subparsers any more
}
END_TEST

static void XMLCALL
onElementDeclFreeModel(void *userData, const XML_Char *name,
                       XML_Content *model) {
  UNUSED_P(name);
  XML_Parser parser = userData;
  XML_FreeContentModel(parser, model);
}

static int XMLCALL
onExternalEntityUnfinishedParse(XML_Parser parser, const XML_Char *context,
                                const XML_Char *base, const XML_Char *systemId,
                                const XML_Char *publicId) {
  UNUSED_P(base);
  UNUSED_P(publicId);

  const char *text;
  XML_Bool isFinal;

  const XML_Char one[] = {ASCII_o, ASCII_n, ASCII_e, '\0'};
  const XML_Char two[] = {ASCII_t, ASCII_w, ASCII_o, '\0'};

  if (xcscmp(systemId, one) == 0) {
    text = "<!ENTITY % pe SYSTEM 'two'>\n<!ELEMENT a ((b %pe; ))>\n";
    isFinal = XML_TRUE;
  } else if (xcscmp(systemId, two) == 0) {
    text = "<!ELEMENT x ";
    // NOTE: This is a violation of contract, returning `XML_STATUS_OK`
    //       requires a tried and successfully finished subparser parse
    isFinal = XML_FALSE;
  } else {
    assert_true(0 && "should not get here");
  }

  XML_Parser subParser = XML_ExternalEntityParserCreate(parser, context, NULL);
  assert_true(subParser != NULL);

  const enum XML_Status st
      = XML_Parse64(subParser, text, strlen(text), isFinal);
  XML_ParserFree(subParser);

  return (st == XML_STATUS_OK) ? XML_STATUS_OK : XML_STATUS_ERROR;
}

// This issue has been reported by multiple people without knowing
// of each others' report:
// - On 2026-09-24 by Bartłomiej Dmitruk of Striga.ai
// - On 2026-10-12 by Thai Duong of Calif.io in collaboration with Anthropic
// - On 2026-11-13 by Ion Tereshenko
// - On 2026-12-04 by Myagmartseren (team Kheshig)
// Thanks to all of you!
START_TEST(test_misc_shared_dtd_robustness_linear) {
  const char *doc = "<!DOCTYPE doc SYSTEM 'one'>\n"
                    "<doc/>";

  XML_Parser parser = XML_ParserCreate(NULL);

  XML_UseParserAsHandlerArg(parser);
  XML_SetParamEntityParsing(parser, XML_PARAM_ENTITY_PARSING_ALWAYS);
  XML_SetElementDeclHandler(parser, onElementDeclFreeModel);
  XML_SetExternalEntityRefHandler(parser, onExternalEntityUnfinishedParse);

#if defined(XML_DTD)
  const enum XML_Error expectedError = XML_ERROR_EXTERNAL_ENTITY_HANDLING;
#else
  const enum XML_Error expectedError = XML_ERROR_NONE;
#endif // defined(XML_STATUS)
  const enum XML_Status expectedStatus
      = ((expectedError == XML_ERROR_NONE) ? XML_STATUS_OK : XML_STATUS_ERROR);

  assert_true(XML_Parse64(parser, doc, strlen(doc), /*isFinal=*/XML_TRUE)
              == expectedStatus);
  assert_true(XML_GetErrorCode(parser) == expectedError);

  XML_ParserFree(parser);
}
END_TEST

// Based on an idea by Ion Tereshenko
START_TEST(test_misc_shared_dtd_robustness_tree) {
  // Speed things up, the test does not use `XML_Parser`.
  if (g_chunkSize != 0
#if defined(XML_TESTING)
      || g_reparseDeferralEnabledDefault
#endif
  )
    return;

  const bool bools[] = {false, true};
  for (size_t i = 0; i < sizeof(bools) / sizeof(bools[0]); i++) {
    XML_Parser p1 = XML_ParserCreate(NULL);
    assert_true(p1 != NULL);
#if defined(XML_DTD)
    XML_Parser p12 = XML_ExternalEntityParserCreate(p1, NULL, NULL);
    assert_true(p12 != NULL);
    XML_Parser p13 = XML_ExternalEntityParserCreate(p1, NULL, NULL);
    assert_true(p13 != NULL);

    // The second parse on `p13` cannot start parsing because they share the
    // DTD with `p12` (and also `p1`).
    const bool useBuffer = bools[i];
    if (useBuffer) {
      assert_true(XML_GetBuffer64(p12, 1) != NULL);
      assert_true(XML_GetBuffer64(p13, 1) != NULL);
      assert_true(XML_ParseBuffer64(p12, 0, /*isFinal*/ XML_FALSE)
                  == XML_STATUS_OK);
      assert_true(XML_ParseBuffer64(p13, 0, /*isFinal*/ XML_FALSE)
                  == XML_STATUS_ERROR);
    } else {
      assert_true(XML_Parse64(p12, "", 0, /*isFinal*/ XML_FALSE)
                  == XML_STATUS_OK);
      assert_true(XML_Parse64(p13, "", 0, /*isFinal*/ XML_FALSE)
                  == XML_STATUS_ERROR);
    }
    assert_true(XML_GetErrorCode(p13) == XML_ERROR_NOT_SAFE_TO_START);

    XML_ParserFree(p13);
    XML_ParserFree(p12);
#endif
    XML_ParserFree(p1);
  }
}
END_TEST

// Idea by Myagmartseren (team Kheshig)
static int
feedExternalEntityText(XML_Parser parser, const XML_Char *context,
                       const XML_Char *base, const XML_Char *systemId,
                       const XML_Char *publicId) {
  assert_true(parser != NULL);
  UNUSED_P(context);
  UNUSED_P(base);
  UNUSED_P(systemId);
  UNUSED_P(publicId);

  XML_Parser subParser = XML_ExternalEntityParserCreate(parser, context, NULL);
  assert_true(subParser != NULL);

  const XML_Char one[] = {ASCII_o, ASCII_n, ASCII_e, '\0'};
  const XML_Char two[] = {ASCII_t, ASCII_w, ASCII_o, '\0'};

  const char *doc = NULL;
  if (xcscmp(systemId, one) == 0) {
    doc = "<!ENTITY % pe SYSTEM 'two'>\n"
          "<!ELEMENT e (%pe; a)>\n";
  } else if (xcscmp(systemId, two) == 0) {
    doc = "<!ELEMENT x (b,c)>\n";
    XML_SetElementDeclHandler(subParser, NULL);
  } else {
    assert_true(0 && "bad system ID");
  }

  enum XML_Status status
      = XML_Parse64(subParser, doc, strlen(doc), /*isFinal*/ XML_TRUE);
  assert_true(status == XML_STATUS_OK || status == XML_STATUS_ERROR);

  XML_ParserFree(subParser);

  return status;
}

static void
freeElementModel(void *userData, const XML_Char *name, XML_Content *model) {
  UNUSED_P(name);
  XML_Parser parser = userData;
  XML_FreeContentModel(parser, model);
}

START_TEST(test_misc_nested_element_false_positive) {
  // Speed things up, the test does not use `XML_Parser`.
  if (g_chunkSize != 0
#if defined(XML_TESTING)
      || g_reparseDeferralEnabledDefault
#endif
  )
    return;

  XML_Parser parser = XML_ParserCreate(NULL);

  const char *const mainDoc = "<!DOCTYPE doc SYSTEM 'one'>\n<doc/>";

  XML_SetUserData(parser, parser);
  XML_SetParamEntityParsing(parser, XML_PARAM_ENTITY_PARSING_ALWAYS);
  XML_SetExternalEntityRefHandler(parser, feedExternalEntityText);
  XML_SetElementDeclHandler(parser, freeElementModel);

#if defined(XML_DTD)
  const enum XML_Error expectedError = XML_ERROR_EXTERNAL_ENTITY_HANDLING;
#else
  const enum XML_Error expectedError = XML_ERROR_NONE;
#endif
  const enum XML_Status expectedStatus
      = ((expectedError == XML_ERROR_NONE) ? XML_STATUS_OK : XML_STATUS_ERROR);

  assert_true(
      XML_Parse64(parser, mainDoc, strlen(mainDoc), /*isFinal*/ XML_TRUE)
      == expectedStatus);
  assert_true(XML_GetErrorCode(parser) == expectedError);

  XML_ParserFree(parser);
}
END_TEST

void
make_miscellaneous_test_case(Suite *s) {
  TCase *tc_misc = tcase_create("miscellaneous tests");

  suite_add_tcase(s, tc_misc);
  tcase_add_checked_fixture(tc_misc, NULL, basic_teardown);

  tcase_add_test(tc_misc, test_misc_alloc_create_parser);
  tcase_add_test(tc_misc, test_misc_alloc_create_parser_with_encoding);
  tcase_add_test(tc_misc, test_misc_null_parser);
  tcase_add_test(tc_misc, test_misc_error_string);
  tcase_add_test(tc_misc, test_misc_error_string_known_codes);
  tcase_add_test(tc_misc, test_misc_version);
  tcase_add_test(tc_misc, test_misc_features);
  tcase_add_test(tc_misc, test_misc_attribute_leak);
  tcase_add_test(tc_misc, test_misc_utf16_no_trailing_high_surrogate);
  tcase_add_test(tc_misc, test_misc_utf16le);
  tcase_add_test(tc_misc, test_misc_utf16_conversion);
  tcase_add_test(tc_misc, test_misc_bad_external_utf16);
  tcase_add_test(tc_misc, test_misc_incomplete_utf16);
  tcase_add_test(tc_misc, test_misc_stop_during_end_handler_issue_240_1);
  tcase_add_test(tc_misc, test_misc_stop_during_end_handler_issue_240_2);
  tcase_add_test__ifdef_xml_dtd(
      tc_misc, test_misc_deny_internal_entity_closing_doctype_issue_317);
  tcase_add_test(tc_misc, test_misc_tag_mismatch_reset_leak);
  tcase_add_test(tc_misc,
                 test_misc_create_external_entity_parser_with_null_context);
  tcase_add_test(tc_misc, test_misc_general_entities_support);
  tcase_add_test(tc_misc, test_misc_char_handler_stop_without_leak);
  tcase_add_test(tc_misc, test_misc_resumeparser_not_crashing);
  tcase_add_test(tc_misc, test_misc_stopparser_rejects_unstarted_parser);
  tcase_add_test(tc_misc, test_misc_parsing_status_of_unstarted_parser);
  tcase_add_test(tc_misc, test_misc_id_attribute_index_of_unstarted_parser);
  tcase_add_test__if_xml_ge(tc_misc, test_renter_loop_finite_content);
  tcase_add_test(tc_misc, test_misc_expected_event_ptr_issue_980);
  tcase_add_test(tc_misc, test_misc_sync_entity_tolerated);
  tcase_add_test(tc_misc, test_misc_async_entity_rejected);
  tcase_add_test(tc_misc, test_misc_no_infinite_loop_issue_1161);
  tcase_add_test(tc_misc, test_misc_calls_forbidden_from_handlers);
  tcase_add_test(tc_misc, test_misc_resume_parser_forbidden_from_handler);
  tcase_add_test(tc_misc, test_misc_unknown_encoding_callbacks_protected);
  tcase_add_test(tc_misc,
                 test_misc_unknown_encoding_release_getter_parser_free);
  tcase_add_test(tc_misc,
                 test_misc_unknown_encoding_release_getter_parser_reset);
  tcase_add_test(tc_misc, test_misc_unknown_encoding_no_source_overread);
  tcase_add_test(tc_misc, test_misc_input_2gb);
  tcase_add_test(tc_misc, test_misc_low_surrogate_mozilla_bug_2053153);
  tcase_add_test(tc_misc, test_misc_storeatts_attssize_allocation);
  tcase_add_test(tc_misc, test_misc_start_doctype_decl_handler_reset);
  tcase_add_test(tc_misc, test_misc_empty_nonfinal_subparser_parse);
  tcase_add_test(tc_misc, test_misc_getinputcontext_from_handlers_only);
  tcase_add_test(tc_misc, test_misc_no_proven_strict_aliasing);
  tcase_add_test(tc_misc, test_misc_xml_declaration_handler_suspension);
  tcase_add_test(tc_misc, test_misc_cdata_entity_suspend_wellformed);
  tcase_add_test(tc_misc, test_misc_cdata_entity_suspend_malformed);
  tcase_add_test(tc_misc, test_misc_hash_salt_refused_after_parsing_finished);
  tcase_add_test(tc_misc, test_misc_reset_parent_with_subparsers);
  tcase_add_test(tc_misc, test_misc_free_parent_with_subparsers);
  tcase_add_test(tc_misc, test_misc_shared_dtd_robustness_linear);
  tcase_add_test(tc_misc, test_misc_shared_dtd_robustness_tree);
  tcase_add_test(tc_misc, test_misc_nested_element_false_positive);
  tcase_add_test(tc_misc,
                 test_misc_protocol_encoding_beats_utf16_detection_issue_1574);
  tcase_add_test(tc_misc, test_misc_unknown_encoding_handler_used_as_given);
  tcase_add_test__ifdef_xml_dtd(
      tc_misc, test_misc_external_entity_keeps_utf16_detection);
}
