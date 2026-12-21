/* Tests related to the internal file `xmlrole.c` of Expat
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

#include "role_tests.h"

#include "common.h"   // for g_chunkSize
#include "internal.h" // for g_reparseDeferralEnabledDefault
#include "xmlrole.h"
#include "xmltok.h" // for XmlGetUtf8InternalEncoding

#include <string.h> // for strlen

START_TEST(test_role_attlist2_for_xml_tok_name) {
  // Speed things up, the test does not use `XML_Parser`.
  if (g_chunkSize != 0
#if defined(XML_TESTING)
      || g_reparseDeferralEnabledDefault
#endif
  )
    return;

  struct TestCase {
    const char *text;
    int expectedRole;
  };
  struct TestCase cases[]
      = {{"CDATA", /*****/ XML_ROLE_ATTRIBUTE_TYPE_CDATA},
         {"ID", /********/ XML_ROLE_ATTRIBUTE_TYPE_ID},
         {"IDREF", /*****/ XML_ROLE_ATTRIBUTE_TYPE_IDREF},
         {"IDREFS", /****/ XML_ROLE_ATTRIBUTE_TYPE_IDREFS},
         {"ENTITY", /****/ XML_ROLE_ATTRIBUTE_TYPE_ENTITY},
         {"ENTITIES", /**/ XML_ROLE_ATTRIBUTE_TYPE_ENTITIES},
         {"NMTOKEN", /***/ XML_ROLE_ATTRIBUTE_TYPE_NMTOKEN},
         {"NMTOKENS", /**/ XML_ROLE_ATTRIBUTE_TYPE_NMTOKENS},
         {"NOTATION", /**/ XML_ROLE_ATTLIST_NONE}};

#if defined(XML_TESTING) // symbol XmlGetUtf8InternalEncoding is not public
  const ENCODING *const enc = XmlGetUtf8InternalEncoding();
#endif

  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    const int expectedRole = cases[i].expectedRole;
    const char *const ptr = cases[i].text;
    set_subtest("%s/%d", ptr, expectedRole);

    const char *const end = ptr + strlen(ptr);
    PROLOG_STATE state;
    memset(&state, 0, sizeof(state));

#if defined(XML_TESTING) // symbol attlist2 is not public
    const int actualRole = attlist2(&state, XML_TOK_NAME, ptr, end, enc);
    assert_true(actualRole == expectedRole);
#else
    UNUSED_P(state);
    UNUSED_P(end);
#endif
  }
}
END_TEST

void
make_role_test_case(Suite *s) {
  TCase *const tc_role = tcase_create("role tests");
  suite_add_tcase(s, tc_role);

  tcase_add_test(tc_role, test_role_attlist2_for_xml_tok_name);
}
