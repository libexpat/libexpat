/* Tests related to the public properties API of Expat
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

#include "props_tests.h"

#include "common.h" // for g_chunkSize
#include "expat.h"
#include "internal.h" // for e.g. EXPAT_ALLOC_TRACKER_ACTIVATION_THRESHOLD_DEFAULT

#include <float.h>
#include <math.h>
#include <stdbool.h>

enum ExpectedType {
  TYPE_BOOL,
  TYPE_DOUBLE,
  TYPE_UINT64,
};

START_TEST(test_props_getter_defaults) {
  // The test is not doing any parsing, so a single run
  // (with `g_chunkSize == 0`) is enough
  if (g_chunkSize != 0)
    return;

  XML_Parser parser = XML_ParserCreate(NULL);
  assert_true(parser != NULL);

#if XML_GE == 1
  // Case XML_PROP_ALLOC_TRACKER_ACTIVATION_THRESHOLD
  {
    uint64_t actionThresholdBytes1 = 123;
    assert_true(XML_GetPropertyUInt64(
                    parser, XML_PROP_ALLOC_TRACKER_ACTIVATION_THRESHOLD,
                    &actionThresholdBytes1)
                == XML_PROP_ERROR_NONE);
    assert_true(actionThresholdBytes1
                == EXPAT_ALLOC_TRACKER_ACTIVATION_THRESHOLD_DEFAULT);
  }

  // Case XML_PROP_ALLOC_TRACKER_MAXIMUM_AMPLIFICATION
  {
    double maximumAmplification1 = 123.456;
    assert_true(XML_GetPropertyDouble(
                    parser, XML_PROP_ALLOC_TRACKER_MAXIMUM_AMPLIFICATION,
                    &maximumAmplification1)
                == XML_PROP_ERROR_NONE);
    assert_true(maximumAmplification1
                == (double)EXPAT_ALLOC_TRACKER_MAXIMUM_AMPLIFICATION_DEFAULT);
  }

  // Case XML_PROP_BILLION_LAUGHS_ACTIVATION_THRESHOLD
  {
    uint64_t actionThresholdBytes2 = 123;
    assert_true(XML_GetPropertyUInt64(
                    parser, XML_PROP_BILLION_LAUGHS_ACTIVATION_THRESHOLD,
                    &actionThresholdBytes2)
                == XML_PROP_ERROR_NONE);
    assert_true(
        actionThresholdBytes2
        == EXPAT_BILLION_LAUGHS_ATTACK_PROTECTION_ACTIVATION_THRESHOLD_DEFAULT);
  }

  // Case XML_PROP_ALLOC_TRACKER_MAXIMUM_AMPLIFICATION
  {
    double maximumAmplification2 = 123.456;
    assert_true(XML_GetPropertyDouble(
                    parser, XML_PROP_BILLION_LAUGHS_MAXIMUM_AMPLIFICATION,
                    &maximumAmplification2)
                == XML_PROP_ERROR_NONE);
    assert_true(
        maximumAmplification2
        == (double)
            EXPAT_BILLION_LAUGHS_ATTACK_PROTECTION_MAXIMUM_AMPLIFICATION_DEFAULT);
  }
#endif

  // Case XML_PROP_REPARSE_DEFERRAL_ENABLED
  XML_Bool reparseDeferralEnabled = XML_FALSE;
  assert_true(XML_GetPropertyBool(parser, XML_PROP_REPARSE_DEFERRAL_ENABLED,
                                  &reparseDeferralEnabled)
              == XML_PROP_ERROR_NONE);

#if defined(XML_TESTING) // because XML_PROP_INVALID is not public API
  assert_true(reparseDeferralEnabled == g_reparseDeferralEnabledDefault);
#else
  assert_true(reparseDeferralEnabled == XML_TRUE);
#endif

#if defined(XML_TESTING) // because XML_PROP_INVALID is not public API
  // Case XML_PROP_INVALID
  XML_Bool dummyBool = XML_FALSE;
  double dummyDouble = 123.456;
  uint64_t dummyUInt64 = 123;
  assert_true(XML_GetPropertyBool(parser, XML_PROP_INVALID, &dummyBool)
              == XML_PROP_ERROR_INVALID_KEY);
  assert_true(XML_GetPropertyDouble(parser, XML_PROP_INVALID, &dummyDouble)
              == XML_PROP_ERROR_INVALID_KEY);
  assert_true(XML_GetPropertyUInt64(parser, XML_PROP_INVALID, &dummyUInt64)
              == XML_PROP_ERROR_INVALID_KEY);
#endif

  XML_ParserFree(parser);
}
END_TEST

START_TEST(test_props_getter_error_parser_null) {
  // The test is not doing any parsing, so a single run
  // (with `g_chunkSize == 0`) is enough
  if (g_chunkSize != 0)
    return;

  XML_Parser parserNonNull = XML_ParserCreate(NULL);
  XML_Parser parsers[] = {parserNonNull, NULL};
  assert_true(parserNonNull != NULL);

  for (size_t i = 0; i < sizeof(parsers) / sizeof(parsers[0]); i++) {
    XML_Parser parser = parsers[i];
    const enum XML_Prop_Error validKeyExpectedError
        = (parser == NULL) ? XML_PROP_ERROR_PARSER_NULL : XML_PROP_ERROR_NONE;
#if defined(XML_TESTING) // because of use of non-public API further down
    // NOTE: Currently the parser is checked for being `NULL` before the key is
    //       being checked for being valid.
    //       That precedence among errors is not considered part of the API
    //       contract: either error would be fine to return.
    const enum XML_Prop_Error invalidKeyExpectedError
        = (parser == NULL) ? XML_PROP_ERROR_PARSER_NULL
                           : XML_PROP_ERROR_INVALID_KEY;
#endif

    XML_Bool dummyBool = XML_FALSE;
    double dummyDouble = 123.456;
    uint64_t dummyUInt64 = 123;

#if XML_GE == 1
    assert_true(
        XML_GetPropertyUInt64(
            parser, XML_PROP_ALLOC_TRACKER_ACTIVATION_THRESHOLD, &dummyUInt64)
        == validKeyExpectedError);
    assert_true(
        XML_GetPropertyDouble(
            parser, XML_PROP_ALLOC_TRACKER_MAXIMUM_AMPLIFICATION, &dummyDouble)
        == validKeyExpectedError);
    assert_true(
        XML_GetPropertyUInt64(
            parser, XML_PROP_BILLION_LAUGHS_ACTIVATION_THRESHOLD, &dummyUInt64)
        == validKeyExpectedError);
    assert_true(
        XML_GetPropertyDouble(
            parser, XML_PROP_BILLION_LAUGHS_MAXIMUM_AMPLIFICATION, &dummyDouble)
        == validKeyExpectedError);
#endif
    assert_true(XML_GetPropertyBool(parser, XML_PROP_REPARSE_DEFERRAL_ENABLED,
                                    &dummyBool)
                == validKeyExpectedError);

#if defined(XML_TESTING) // because XML_PROP_INVALID is not public API
    assert_true(XML_GetPropertyBool(parser, XML_PROP_INVALID, &dummyBool)
                == invalidKeyExpectedError);
    assert_true(XML_GetPropertyDouble(parser, XML_PROP_INVALID, &dummyDouble)
                == invalidKeyExpectedError);
    assert_true(XML_GetPropertyUInt64(parser, XML_PROP_INVALID, &dummyUInt64)
                == invalidKeyExpectedError);
#endif
  }

  XML_ParserFree(parserNonNull);
}
END_TEST

START_TEST(test_props_getter_error_invalid_key) {
  // The test is not doing any parsing, so a single run
  // (with `g_chunkSize == 0`) is enough
  if (g_chunkSize != 0)
    return;

  XML_Parser parser = XML_ParserCreate(NULL);
  assert_true(parser != NULL);

#if defined(XML_TESTING) // because XML_PROP_INVALID is not public API
  XML_Bool dummyBool = XML_FALSE;
  double dummyDouble = 123.456;
  uint64_t dummyUInt64 = 123;

  assert_true(XML_GetPropertyBool(parser, XML_PROP_INVALID, &dummyBool)
              == XML_PROP_ERROR_INVALID_KEY);
  assert_true(XML_GetPropertyDouble(parser, XML_PROP_INVALID, &dummyDouble)
              == XML_PROP_ERROR_INVALID_KEY);
  assert_true(XML_GetPropertyUInt64(parser, XML_PROP_INVALID, &dummyUInt64)
              == XML_PROP_ERROR_INVALID_KEY);
#endif

  XML_ParserFree(parser);
}
END_TEST

START_TEST(test_props_getter_error_invalid_type) {
  // The test is not doing any parsing, so a single run
  // (with `g_chunkSize == 0`) is enough
  if (g_chunkSize != 0)
    return;

  struct TestCase {
    enum XML_Parser_Property key;
    enum ExpectedType expectedType;
  };

  struct TestCase cases[] = {
#if XML_GE == 1
      {XML_PROP_ALLOC_TRACKER_ACTIVATION_THRESHOLD, TYPE_UINT64},
      {XML_PROP_ALLOC_TRACKER_MAXIMUM_AMPLIFICATION, TYPE_DOUBLE},
      {XML_PROP_BILLION_LAUGHS_ACTIVATION_THRESHOLD, TYPE_UINT64},
      {XML_PROP_BILLION_LAUGHS_MAXIMUM_AMPLIFICATION, TYPE_DOUBLE},
#endif
      {XML_PROP_REPARSE_DEFERRAL_ENABLED, TYPE_BOOL},
  };

  XML_Bool dummyBool = XML_FALSE;
  double dummyDouble = 123.456;
  uint64_t dummyUInt64 = 123;

  XML_Parser parser = XML_ParserCreate(NULL);
  assert_true(parser != NULL);

  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    struct TestCase *const testCase = cases + i;
    set_subtest("property %d", (int)testCase->key);

    const enum XML_Prop_Error expectedBoolError
        = (testCase->expectedType == TYPE_BOOL) ? XML_PROP_ERROR_NONE
                                                : XML_PROP_ERROR_INVALID_TYPE;
    const enum XML_Prop_Error expectedDoubleError
        = (testCase->expectedType == TYPE_DOUBLE) ? XML_PROP_ERROR_NONE
                                                  : XML_PROP_ERROR_INVALID_TYPE;
    const enum XML_Prop_Error expectedUInt64Error
        = (testCase->expectedType == TYPE_UINT64) ? XML_PROP_ERROR_NONE
                                                  : XML_PROP_ERROR_INVALID_TYPE;

    assert_true(XML_GetPropertyBool(parser, testCase->key, &dummyBool)
                == expectedBoolError);
    assert_true(XML_GetPropertyDouble(parser, testCase->key, &dummyDouble)
                == expectedDoubleError);
    assert_true(XML_GetPropertyUInt64(parser, testCase->key, &dummyUInt64)
                == expectedUInt64Error);
  }

  XML_ParserFree(parser);
}
END_TEST

START_TEST(test_props_getter_error_invalid_value) {
  // The test is not doing any parsing, so a single run
  // (with `g_chunkSize == 0`) is enough
  if (g_chunkSize != 0)
    return;

  enum XML_Parser_Property keys[] = {
#if XML_GE == 1
      XML_PROP_ALLOC_TRACKER_ACTIVATION_THRESHOLD,
      XML_PROP_ALLOC_TRACKER_MAXIMUM_AMPLIFICATION,
      XML_PROP_BILLION_LAUGHS_ACTIVATION_THRESHOLD,
      XML_PROP_BILLION_LAUGHS_MAXIMUM_AMPLIFICATION,
#endif
      XML_PROP_REPARSE_DEFERRAL_ENABLED,
  };

  XML_Parser parser = XML_ParserCreate(NULL);
  assert_true(parser != NULL);

  for (size_t i = 0; i < sizeof(keys) / sizeof(keys[0]); i++) {
    const enum XML_Parser_Property key = keys[i];
    set_subtest("property %d", (int)key);

    // NOTE: Currently the value output pointer is checked for being `NULL`
    //       before the key is being checked for being valid.
    //       That precedence among errors is not considered part of the API
    //       contract: either error would be fine to return.
    assert_true(XML_GetPropertyBool(parser, key, NULL)
                == XML_PROP_ERROR_INVALID_VALUE);
    assert_true(XML_GetPropertyDouble(parser, key, NULL)
                == XML_PROP_ERROR_INVALID_VALUE);
    assert_true(XML_GetPropertyUInt64(parser, key, NULL)
                == XML_PROP_ERROR_INVALID_VALUE);
  }

  XML_ParserFree(parser);
}
END_TEST

START_TEST(test_props_setter_effective) {
  // The test is not doing any parsing, so a single run
  // (with `g_chunkSize == 0`) is enough
  if (g_chunkSize != 0)
    return;

  struct TestCase {
    enum XML_Parser_Property key;
    enum ExpectedType expectedType;
  };

  struct TestCase cases[] = {
#if XML_GE == 1
      {XML_PROP_ALLOC_TRACKER_ACTIVATION_THRESHOLD, TYPE_UINT64},
      {XML_PROP_ALLOC_TRACKER_MAXIMUM_AMPLIFICATION, TYPE_DOUBLE},
      {XML_PROP_BILLION_LAUGHS_ACTIVATION_THRESHOLD, TYPE_UINT64},
      {XML_PROP_BILLION_LAUGHS_MAXIMUM_AMPLIFICATION, TYPE_DOUBLE},
#endif
      {XML_PROP_REPARSE_DEFERRAL_ENABLED, TYPE_BOOL},
  };

  XML_Parser parser = XML_ParserCreate(NULL);
  assert_true(parser != NULL);

  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    struct TestCase *const testCase = cases + i;
    set_subtest("property %d", (int)testCase->key);

    switch (testCase->expectedType) {
    case TYPE_BOOL: {
      // Get original value
#if defined(XML_TESTING)
      XML_Bool valueOne = ! g_reparseDeferralEnabledDefault;
#else
      XML_Bool valueOne = XML_FALSE;
#endif
      assert_true(XML_GetPropertyBool(parser, testCase->key, &valueOne)
                  == XML_PROP_ERROR_NONE);
      const XML_Bool valueTwo = ((valueOne == XML_TRUE) ? XML_FALSE : XML_TRUE);
      assert_true(valueTwo != valueOne); // self-test

      // Test: Set with reported success
      assert_true(XML_SetPropertyBool(parser, testCase->key, valueTwo)
                  == XML_PROP_ERROR_NONE);
      XML_Bool valueThree = valueOne;
      assert_true(valueThree != valueTwo); // self-test

      // Test: Whether the new value has become effective
      assert_true(XML_GetPropertyBool(parser, testCase->key, &valueThree)
                  == XML_PROP_ERROR_NONE);
      assert_true(valueThree == valueTwo);
      break;
    }
    case TYPE_DOUBLE: {
      // Get original value
      double valueOne = 1.23;
      assert_true(XML_GetPropertyDouble(parser, testCase->key, &valueOne)
                  == XML_PROP_ERROR_NONE);
      const double valueTwo = 4.56;
      assert_true(valueTwo != valueOne); // self-test

      // Test: Set with reported success
      assert_true(XML_SetPropertyDouble(parser, testCase->key, valueTwo)
                  == XML_PROP_ERROR_NONE);
      double valueThree = 7.89;
      assert_true(valueThree != valueTwo); // self-test

      // Test: Whether the new value has become effective
      assert_true(XML_GetPropertyDouble(parser, testCase->key, &valueThree)
                  == XML_PROP_ERROR_NONE);
      assert_true((float)valueThree == (float)valueTwo);
      break;
    }
    case TYPE_UINT64: {
      // Get original value
      uint64_t valueOne = 123;
      assert_true(XML_GetPropertyUInt64(parser, testCase->key, &valueOne)
                  == XML_PROP_ERROR_NONE);
      const uint64_t valueTwo = 456;
      assert_true(valueTwo != valueOne); // self-test

      // Test: Set with reported success
      assert_true(XML_SetPropertyUInt64(parser, testCase->key, valueTwo)
                  == XML_PROP_ERROR_NONE);
      uint64_t valueThree = 789;
      assert_true(valueThree != valueTwo); // self-test

      // Test: Whether the new value has become effective
      assert_true(XML_GetPropertyUInt64(parser, testCase->key, &valueThree)
                  == XML_PROP_ERROR_NONE);
      assert_true(valueThree == valueTwo);
      break;
    }
    default:
      fail("unsupported type");
    }
  }

  XML_ParserFree(parser);
}
END_TEST

START_TEST(test_props_setter_error_parser_null) {
  // The test is not doing any parsing, so a single run
  // (with `g_chunkSize == 0`) is enough
  if (g_chunkSize != 0)
    return;

  struct TestCase {
    enum XML_Parser_Property key;
    enum ExpectedType expectedType;
  };

  struct TestCase cases[] = {
#if XML_GE == 1
      {XML_PROP_ALLOC_TRACKER_ACTIVATION_THRESHOLD, TYPE_UINT64},
      {XML_PROP_ALLOC_TRACKER_MAXIMUM_AMPLIFICATION, TYPE_DOUBLE},
      {XML_PROP_BILLION_LAUGHS_ACTIVATION_THRESHOLD, TYPE_UINT64},
      {XML_PROP_BILLION_LAUGHS_MAXIMUM_AMPLIFICATION, TYPE_DOUBLE},
#endif
      {XML_PROP_REPARSE_DEFERRAL_ENABLED, TYPE_BOOL},
  };

  XML_Parser parserNonNull = XML_ParserCreate(NULL);
  XML_Parser parsers[] = {parserNonNull, NULL};
  assert_true(parserNonNull != NULL);

  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    struct TestCase *const testCase = cases + i;
    for (size_t j = 0; j < sizeof(parsers) / sizeof(parsers[0]); j++) {
      XML_Parser parser = parsers[j];
      set_subtest("property %d, parser %s", (int)testCase->key,
                  (parser == NULL) ? "NULL" : "non-NULL");

      const enum XML_Prop_Error expected
          = ((parser == NULL) ? XML_PROP_ERROR_PARSER_NULL
                              : XML_PROP_ERROR_NONE);

      enum XML_Prop_Error actual
          = XML_PROP_ERROR_INVALID_TYPE; // i.e. some value unequal to
                                         // `expected`
      // above
      assert_true(actual != expected); // self-test

      switch (testCase->expectedType) {
      case TYPE_BOOL:
#if defined(XML_TESTING)
        actual = XML_SetPropertyBool(parser, testCase->key,
                                     ! g_reparseDeferralEnabledDefault);
#else
        actual = XML_SetPropertyBool(parser, testCase->key, XML_FALSE);
#endif
        break;
      case TYPE_DOUBLE:
        actual = XML_SetPropertyDouble(parser, testCase->key, 456.789);
        break;
      case TYPE_UINT64:
        actual = XML_SetPropertyUInt64(parser, testCase->key, 456);
        break;
      default:
        fail("unsupported type");
      }
      assert_true(actual == expected);
    }
  }

  XML_ParserFree(parserNonNull);
}
END_TEST

START_TEST(test_props_setter_error_parser_not_root) {
  // The test is not doing any parsing, so a single run
  // (with `g_chunkSize == 0`) is enough
  if (g_chunkSize != 0)
    return;

  struct TestCase {
    enum XML_Parser_Property key;
    enum ExpectedType expectedType;
    bool needsRootParser;
  };

  struct TestCase cases[] = {
#if XML_GE == 1
      {XML_PROP_ALLOC_TRACKER_ACTIVATION_THRESHOLD, TYPE_UINT64, true},
      {XML_PROP_ALLOC_TRACKER_MAXIMUM_AMPLIFICATION, TYPE_DOUBLE, true},
      {XML_PROP_BILLION_LAUGHS_ACTIVATION_THRESHOLD, TYPE_UINT64, true},
      {XML_PROP_BILLION_LAUGHS_MAXIMUM_AMPLIFICATION, TYPE_DOUBLE, true},
#endif
      {XML_PROP_REPARSE_DEFERRAL_ENABLED, TYPE_BOOL, false},
  };

  XML_Parser parser = XML_ParserCreate(NULL);
  assert_true(parser != NULL);
  XML_Parser subParser = XML_ExternalEntityParserCreate(parser, NULL, NULL);
#if defined(XML_DTD)
  assert_true(subParser != NULL);

  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    struct TestCase *const testCase = cases + i;
    set_subtest("property %d", (int)testCase->key);

    const enum XML_Prop_Error expected
        = (testCase->needsRootParser ? XML_PROP_ERROR_PARSER_NOT_ROOT
                                     : XML_PROP_ERROR_NONE);

    enum XML_Prop_Error actual
        = XML_PROP_ERROR_INVALID_TYPE; // i.e. some value unequal to `expected`
                                       // above
    assert_true(actual != expected);   // self-test

    switch (testCase->expectedType) {
    case TYPE_BOOL:
#  if defined(XML_TESTING)
      actual = XML_SetPropertyBool(subParser, testCase->key,
                                   ! g_reparseDeferralEnabledDefault);
#  else
      actual = XML_SetPropertyBool(subParser, testCase->key, XML_FALSE);
#  endif
      break;
    case TYPE_DOUBLE:
      actual = XML_SetPropertyDouble(subParser, testCase->key, 456.789);
      break;
    case TYPE_UINT64:
      actual = XML_SetPropertyUInt64(subParser, testCase->key, 456);
      break;
    default:
      fail("unsupported type");
    }

    assert_true(actual == expected);
  }

  XML_ParserFree(subParser);
#else // ! defined(XML_DTD)
  assert_true(subParser == NULL);
  UNUSED_P(cases);
#endif
  XML_ParserFree(parser);
}
END_TEST

START_TEST(test_props_setter_error_parser_started) {
  // The test is not doing any (real) parsing, so a single run
  // (with `g_chunkSize == 0`) is enough
  if (g_chunkSize != 0)
    return;

  struct TestCase {
    enum XML_Parser_Property key;
    enum ExpectedType expectedType;
  };

  struct TestCase cases[] = {
#if XML_GE == 1
      {XML_PROP_ALLOC_TRACKER_ACTIVATION_THRESHOLD, TYPE_UINT64},
      {XML_PROP_ALLOC_TRACKER_MAXIMUM_AMPLIFICATION, TYPE_DOUBLE},
      {XML_PROP_BILLION_LAUGHS_ACTIVATION_THRESHOLD, TYPE_UINT64},
      {XML_PROP_BILLION_LAUGHS_MAXIMUM_AMPLIFICATION, TYPE_DOUBLE},
#endif
      {XML_PROP_REPARSE_DEFERRAL_ENABLED, TYPE_BOOL},
  };

  XML_Parser parser = XML_ParserCreate(NULL);
  assert_true(parser != NULL);

  // Get the parser into state "parsing started"
  XML_ParsingStatus parsingStatus;
  XML_GetParsingStatus(parser, &parsingStatus);
  assert_true(parsingStatus.parsing == XML_INITIALIZED); // Self-test
  assert_true(XML_Parse_SINGLE_BYTES(parser, "", 0, /*isFInal=*/XML_FALSE)
              == XML_STATUS_OK);
  XML_GetParsingStatus(parser, &parsingStatus);
  assert_true(parsingStatus.parsing == XML_PARSING);

  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    struct TestCase *const testCase = cases + i;
    set_subtest("property %d", (int)testCase->key);

    switch (testCase->expectedType) {
    case TYPE_BOOL: {
      // Get original value
#if defined(XML_TESTING)
      XML_Bool valueOne = ! g_reparseDeferralEnabledDefault;
#else
      XML_Bool valueOne = XML_FALSE;
#endif
      assert_true(XML_GetPropertyBool(parser, testCase->key, &valueOne)
                  == XML_PROP_ERROR_NONE);
      const XML_Bool valueTwo = ((valueOne == XML_TRUE) ? XML_FALSE : XML_TRUE);
      assert_true(valueTwo != valueOne); // self-test

      // Test: Set with reported success
      assert_true(XML_SetPropertyBool(parser, testCase->key, valueTwo)
                  == XML_PROP_ERROR_NONE);
      XML_Bool valueThree = valueOne;
      assert_true(valueThree != valueTwo); // self-test

      // Test: Whether the new value has become effective
      assert_true(XML_GetPropertyBool(parser, testCase->key, &valueThree)
                  == XML_PROP_ERROR_NONE);
      assert_true(valueThree == valueTwo); // i.e. new value applied
      break;
    }
    case TYPE_DOUBLE: {
      // Get original value
      double valueOne = 1.23;
      assert_true(XML_GetPropertyDouble(parser, testCase->key, &valueOne)
                  == XML_PROP_ERROR_NONE);
      const double valueTwo = 4.56;
      assert_true(valueTwo != valueOne); // self-test

      // Test: Set with reported success
      assert_true(XML_SetPropertyDouble(parser, testCase->key, valueTwo)
                  == XML_PROP_ERROR_NONE);
      double valueThree = 7.89;
      assert_true(valueThree != valueTwo); // self-test

      // Test: Whether the new value has become effective
      assert_true(XML_GetPropertyDouble(parser, testCase->key, &valueThree)
                  == XML_PROP_ERROR_NONE);
      assert_true((float)valueThree
                  == (float)valueTwo); // i.e. new value applied
      break;
    }
    case TYPE_UINT64: {
      // Get original value
      uint64_t valueOne = 123;
      assert_true(XML_GetPropertyUInt64(parser, testCase->key, &valueOne)
                  == XML_PROP_ERROR_NONE);
      const uint64_t valueTwo = 456;
      assert_true(valueTwo != valueOne); // self-test

      // Test: Set with reported success
      assert_true(XML_SetPropertyUInt64(parser, testCase->key, valueTwo)
                  == XML_PROP_ERROR_NONE);
      uint64_t valueThree = 789;
      assert_true(valueThree != valueTwo); // self-test

      // Test: Whether the new value has become effective
      assert_true(XML_GetPropertyUInt64(parser, testCase->key, &valueThree)
                  == XML_PROP_ERROR_NONE);
      assert_true(valueThree == valueTwo); // i.e. new value applied
      break;
    }
    default:
      fail("unsupported type");
    }
  }

  XML_ParserFree(parser);
}
END_TEST

START_TEST(test_props_setter_error_invalid_key) {
  // The test is not doing any parsing, so a single run
  // (with `g_chunkSize == 0`) is enough
  if (g_chunkSize != 0)
    return;

  XML_Parser parser = XML_ParserCreate(NULL);
  assert_true(parser != NULL);

#if defined(XML_TESTING) // because XML_PROP_INVALID is not public API
  assert_true(XML_SetPropertyBool(parser, XML_PROP_INVALID,
                                  ! g_reparseDeferralEnabledDefault)
              == XML_PROP_ERROR_INVALID_KEY);
  assert_true(XML_SetPropertyDouble(parser, XML_PROP_INVALID, 123.456)
              == XML_PROP_ERROR_INVALID_KEY);
  assert_true(XML_SetPropertyUInt64(parser, XML_PROP_INVALID, 123)
              == XML_PROP_ERROR_INVALID_KEY);
#endif

  XML_ParserFree(parser);
}
END_TEST

START_TEST(test_props_setter_error_invalid_type) {
  // The test is not doing any parsing, so a single run
  // (with `g_chunkSize == 0`) is enough
  if (g_chunkSize != 0)
    return;

  struct TestCase {
    enum XML_Parser_Property key;
    enum ExpectedType expectedType;
  };

  struct TestCase cases[] = {
#if XML_GE == 1
      {XML_PROP_ALLOC_TRACKER_ACTIVATION_THRESHOLD, TYPE_UINT64},
      {XML_PROP_ALLOC_TRACKER_MAXIMUM_AMPLIFICATION, TYPE_DOUBLE},
      {XML_PROP_BILLION_LAUGHS_ACTIVATION_THRESHOLD, TYPE_UINT64},
      {XML_PROP_BILLION_LAUGHS_MAXIMUM_AMPLIFICATION, TYPE_DOUBLE},
#endif
      {XML_PROP_REPARSE_DEFERRAL_ENABLED, TYPE_BOOL},
  };

  XML_Parser parser = XML_ParserCreate(NULL);
  assert_true(parser != NULL);

  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    struct TestCase *const testCase = cases + i;
    set_subtest("property %d", (int)testCase->key);

    const enum XML_Prop_Error expectedErrorBool
        = ((testCase->expectedType == TYPE_BOOL) ? XML_PROP_ERROR_NONE
                                                 : XML_PROP_ERROR_INVALID_TYPE);
    const enum XML_Prop_Error expectedErrorDouble
        = ((testCase->expectedType == TYPE_DOUBLE)
               ? XML_PROP_ERROR_NONE
               : XML_PROP_ERROR_INVALID_TYPE);
    const enum XML_Prop_Error expectedErrorUInt64
        = ((testCase->expectedType == TYPE_UINT64)
               ? XML_PROP_ERROR_NONE
               : XML_PROP_ERROR_INVALID_TYPE);

#if defined(XML_TESTING)
    const XML_Bool value = ! g_reparseDeferralEnabledDefault;
#else
    const XML_Bool value = XML_FALSE;
#endif

    assert_true(XML_SetPropertyBool(parser, testCase->key, value)
                == expectedErrorBool);
    assert_true(XML_SetPropertyDouble(parser, testCase->key, 456.789)
                == expectedErrorDouble);
    assert_true(XML_SetPropertyUInt64(parser, testCase->key, 456)
                == expectedErrorUInt64);
  }

  XML_ParserFree(parser);
}
END_TEST

START_TEST(test_props_setter_error_invalid_value) {
  // The test is not doing any parsing, so a single run
  // (with `g_chunkSize == 0`) is enough
  if (g_chunkSize != 0)
    return;

  XML_Parser parser = XML_ParserCreate(NULL);
  assert_true(parser != NULL);

#if XML_GE == 1
  struct TestCase {
    enum XML_Parser_Property key;
    // NOTE: Neither `uint64_t`- nor `XML_Bool`-based properties have any
    //       invalid in-dimension values, so we are only testing `double`-based
    //       property values here.
    double value;
    bool valueValid;
  };

  struct TestCase cases[] = {
      // XML_PROP_ALLOC_TRACKER_MAXIMUM_AMPLIFICATION
      {XML_PROP_ALLOC_TRACKER_MAXIMUM_AMPLIFICATION, -HUGE_VAL, false},
      {XML_PROP_ALLOC_TRACKER_MAXIMUM_AMPLIFICATION, -1.0, false},
      {XML_PROP_ALLOC_TRACKER_MAXIMUM_AMPLIFICATION, -0.9, false},
      {XML_PROP_ALLOC_TRACKER_MAXIMUM_AMPLIFICATION, 0.0, false},
      {XML_PROP_ALLOC_TRACKER_MAXIMUM_AMPLIFICATION, 0.9, false},
      {XML_PROP_ALLOC_TRACKER_MAXIMUM_AMPLIFICATION, 1.0, true},
      {XML_PROP_ALLOC_TRACKER_MAXIMUM_AMPLIFICATION, HUGE_VAL, true},
      // XML_PROP_BILLION_LAUGHS_MAXIMUM_AMPLIFICATION
      {XML_PROP_BILLION_LAUGHS_MAXIMUM_AMPLIFICATION, -HUGE_VAL, false},
      {XML_PROP_BILLION_LAUGHS_MAXIMUM_AMPLIFICATION, -1.0, false},
      {XML_PROP_BILLION_LAUGHS_MAXIMUM_AMPLIFICATION, -0.9, false},
      {XML_PROP_BILLION_LAUGHS_MAXIMUM_AMPLIFICATION, 0.0, false},
      {XML_PROP_BILLION_LAUGHS_MAXIMUM_AMPLIFICATION, 0.9, false},
      {XML_PROP_BILLION_LAUGHS_MAXIMUM_AMPLIFICATION, 1.0, true},
      {XML_PROP_BILLION_LAUGHS_MAXIMUM_AMPLIFICATION, HUGE_VAL, true},
  };

  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    struct TestCase *const testCase = cases + i;
    const enum XML_Prop_Error expected
        = (testCase->valueValid ? XML_PROP_ERROR_NONE
                                : XML_PROP_ERROR_INVALID_VALUE);
    assert_true(XML_SetPropertyDouble(parser, testCase->key, testCase->value)
                == expected);
  }
#endif

  XML_ParserFree(parser);
}
END_TEST

START_TEST(test_props_setter_double_invalid_sub_one_and_extremes) {
  // The test is not doing any parsing, so a single run
  // (with `g_chunkSize == 0`) is enough
  if (g_chunkSize != 0)
    return;

#if XML_GE == 1
  const enum XML_Parser_Property keys[] = {
      XML_PROP_ALLOC_TRACKER_MAXIMUM_AMPLIFICATION,
      XML_PROP_BILLION_LAUGHS_MAXIMUM_AMPLIFICATION,
  };

  // Exact binary IEEE-754 doubles (safe against 32-bit x87 extended precision):
  // - `justBelowOne` is strictly < 1.0 yet rounds up to 1.0f when narrowed
  //   to `float`.
  // - `-DBL_MAX` and `-aboveFltMax` lie outside `float` range.
  const double initialValue = 42.5;
  const double sentinelValue = 123.5;
  const double justBelowOne = 1.0 - (double)FLT_EPSILON * 0.125;
  const double aboveFltMax = (double)FLT_MAX * 2.0;

  assert_true(justBelowOne < 1.0);
  assert_true((float)justBelowOne == 1.0f);
  assert_true(aboveFltMax > (double)FLT_MAX);
  assert_true(aboveFltMax < HUGE_VAL);

  const double invalidValues[] = {
      (double)NAN,
      -DBL_MAX,
      -aboveFltMax,
      justBelowOne,
  };

  XML_Parser parser = XML_ParserCreate(NULL);
  assert_true(parser != NULL);

  for (size_t k = 0; k < sizeof(keys) / sizeof(keys[0]); k++) {
    const enum XML_Parser_Property key = keys[k];

    assert_true(XML_SetPropertyDouble(parser, key, initialValue)
                == XML_PROP_ERROR_NONE);

    // Invalid values must be rejected without modifying the stored property
    for (size_t i = 0; i < sizeof(invalidValues) / sizeof(invalidValues[0]);
         i++) {
      set_subtest("invalid property %d, case %lu", (int)key, (unsigned long)i);
      assert_true(XML_SetPropertyDouble(parser, key, invalidValues[i])
                  == XML_PROP_ERROR_INVALID_VALUE);

      double actual = sentinelValue;
      assert_true(XML_GetPropertyDouble(parser, key, &actual)
                  == XML_PROP_ERROR_NONE);
      assert_true(actual == initialValue);
    }
  }

  // Non-root subparsers must cleanly reject out-of-float-range values with
  // XML_PROP_ERROR_PARSER_NOT_ROOT
  const XML_Char *const contexts[] = {
      XCS(""),
#  if defined(XML_DTD)
      NULL,
#  endif
  };
  const double outOfFloatRange[] = {-DBL_MAX, DBL_MAX};

  for (size_t c = 0; c < sizeof(contexts) / sizeof(contexts[0]); c++) {
    XML_Parser subParser
        = XML_ExternalEntityParserCreate(parser, contexts[c], NULL);
    assert_true(subParser != NULL);

    for (size_t k = 0; k < sizeof(keys) / sizeof(keys[0]); k++) {
      for (size_t v = 0;
           v < sizeof(outOfFloatRange) / sizeof(outOfFloatRange[0]); v++) {
        set_subtest("subparser context %s, property %d, case %lu",
                    contexts[c] ? "\"\"" : "NULL", (int)keys[k],
                    (unsigned long)v);
        assert_true(
            XML_SetPropertyDouble(subParser, keys[k], outOfFloatRange[v])
            == XML_PROP_ERROR_PARSER_NOT_ROOT);
      }
    }

    XML_ParserFree(subParser);
  }

  XML_ParserFree(parser);
#endif
}
END_TEST

START_TEST(test_props_setter_double_finite_range_and_precision) {
  // The test is not doing any parsing, so a single run
  // (with `g_chunkSize == 0`) is enough
  if (g_chunkSize != 0)
    return;

#if XML_GE == 1
  const enum XML_Parser_Property keys[] = {
      XML_PROP_ALLOC_TRACKER_MAXIMUM_AMPLIFICATION,
      XML_PROP_BILLION_LAUGHS_MAXIMUM_AMPLIFICATION,
  };

  // Exact binary IEEE-754 doubles (safe against 32-bit x87 extended precision):
  // - `justAboveOne` is strictly > 1.0 yet truncates to 1.0f in `float`.
  // - `aboveFltMax` and `DBL_MAX` exceed `FLT_MAX`, where narrowing to `float`
  //   would invoke C99 UB (outside Annex F) or overflow to +INFINITY.
  const double sentinelValue = 123.5;
  const double justAboveOne = 1.0 + (double)FLT_EPSILON * 0.25;
  const double aboveFltMax = (double)FLT_MAX * 2.0;

  assert_true(justAboveOne > 1.0);
  assert_true((float)justAboveOne == 1.0f);
  assert_true(aboveFltMax > (double)FLT_MAX);
  assert_true(aboveFltMax < HUGE_VAL);

  const double validFiniteValues[] = {
      justAboveOne,
      (double)FLT_MAX,
      aboveFltMax,
      DBL_MAX,
  };

  XML_Parser parser = XML_ParserCreate(NULL);
  assert_true(parser != NULL);

  for (size_t k = 0; k < sizeof(keys) / sizeof(keys[0]); k++) {
    const enum XML_Parser_Property key = keys[k];

    for (size_t i = 0;
         i < sizeof(validFiniteValues) / sizeof(validFiniteValues[0]); i++) {
      set_subtest("valid property %d, case %lu", (int)key, (unsigned long)i);
      const double expected = validFiniteValues[i];
      assert_true(XML_SetPropertyDouble(parser, key, expected)
                  == XML_PROP_ERROR_NONE);

      double actual = sentinelValue;
      assert_true(XML_GetPropertyDouble(parser, key, &actual)
                  == XML_PROP_ERROR_NONE);
      assert_true(actual == expected);
      assert_true(actual < HUGE_VAL);
      assert_true(actual > 1.0);
    }
  }

  XML_ParserFree(parser);
#endif
}
END_TEST

START_TEST(test_props_setter_double_alloc_tracker_finite_vs_infinity) {
  // The test is not doing any parsing, so a single run
  // (with `g_chunkSize == 0`) is enough
  if (g_chunkSize != 0)
    return;

#if XML_GE == 1
  // Finite limits > FLT_MAX (such as DBL_MAX) must NOT overflow to +INFINITY
  // and bypass allocation-tracker enforcement when countBytesDirect == 0.
  XML_Parser parser = XML_ParserCreate(NULL);
  assert_true(parser != NULL);

  assert_true(XML_SetPropertyUInt64(
                  parser, XML_PROP_ALLOC_TRACKER_ACTIVATION_THRESHOLD, 0)
              == XML_PROP_ERROR_NONE);
  assert_true(XML_SetPropertyDouble(
                  parser, XML_PROP_ALLOC_TRACKER_MAXIMUM_AMPLIFICATION, DBL_MAX)
              == XML_PROP_ERROR_NONE);

  // With countBytesDirect == 0, amplification is +INFINITY, which strictly
  // exceeds finite DBL_MAX and must block the allocation.
  assert_true(XML_SetEncoding(parser, XCS("UTF-8")) == XML_STATUS_ERROR);

  // Explicit +INFINITY (HUGE_VAL) disables the limit and permits allocation.
  assert_true(
      XML_SetPropertyDouble(
          parser, XML_PROP_ALLOC_TRACKER_MAXIMUM_AMPLIFICATION, HUGE_VAL)
      == XML_PROP_ERROR_NONE);
  assert_true(XML_SetEncoding(parser, XCS("UTF-8")) == XML_STATUS_OK);

  XML_ParserFree(parser);
#endif
}
END_TEST

void
make_props_test_case(Suite *s) {
  TCase *const tc_props = tcase_create("properties tests");
  suite_add_tcase(s, tc_props);

  tcase_add_test(tc_props, test_props_getter_defaults);
  tcase_add_test(tc_props, test_props_getter_error_parser_null);
  tcase_add_test(tc_props, test_props_getter_error_invalid_key);
  tcase_add_test(tc_props, test_props_getter_error_invalid_type);
  tcase_add_test(tc_props, test_props_getter_error_invalid_value);

  tcase_add_test(tc_props, test_props_setter_effective);
  tcase_add_test(tc_props, test_props_setter_error_parser_null);
  tcase_add_test(tc_props, test_props_setter_error_parser_not_root);
  tcase_add_test(tc_props, test_props_setter_error_parser_started);
  tcase_add_test(tc_props, test_props_setter_error_invalid_key);
  tcase_add_test(tc_props, test_props_setter_error_invalid_type);
  tcase_add_test(tc_props, test_props_setter_error_invalid_value);
  tcase_add_test(tc_props,
                 test_props_setter_double_invalid_sub_one_and_extremes);
  tcase_add_test(tc_props, test_props_setter_double_finite_range_and_precision);
  tcase_add_test(tc_props,
                 test_props_setter_double_alloc_tracker_finite_vs_infinity);
}
