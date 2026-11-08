#include <unity.h>
#include "ess_core.h"
using namespace ess;

void setUp() {}
void tearDown() {}

void test_names() {
  TEST_ASSERT_TRUE(isValidName("photo.jpg"));
  TEST_ASSERT_TRUE(isValidName("नोट्स.txt"));  // UTF-8 ok
  TEST_ASSERT_TRUE(isValidName("a b"));
  const char* bad[] = {"", ".", "..", ".hidden", " x", "x ", "x.", "a/b", "a\\b", "a:b",
                       "a*b", "a?b", "a\"b", "a<b", "a>b", "a|b", "CON", "con.txt", "COM1", "lpt9.log"};
  for (auto b : bad) TEST_ASSERT_FALSE_MESSAGE(isValidName(b), b);
  TEST_ASSERT_FALSE(isValidName(std::string("a\nb")));
  TEST_ASSERT_FALSE(isValidName(std::string(101, 'a')));
  TEST_ASSERT_TRUE(isValidName("COM10"));
}

void test_paths() {
  TEST_ASSERT_TRUE(isValidPath("/"));
  TEST_ASSERT_TRUE(isValidPath("/a/b.txt"));
  const char* bad[] = {"", "a", "/a/", "//a", "/../etc", "/a/../b", "/a/./b", "/.ess-tmp",
                       "/.ess-tmp/x.part", "\\a", "/a\\..\\b"};
  for (auto b : bad) TEST_ASSERT_FALSE_MESSAGE(isValidPath(b), b);
  TEST_ASSERT_FALSE(isValidPath("/1/2/3/4/5/6/7/8/9"));
  TEST_ASSERT_TRUE(isValidPath("/1/2/3/4/5/6/7/8"));
}

void test_join_parent() {
  TEST_ASSERT_EQUAL_STRING("/a", joinPath("/", "a").c_str());
  TEST_ASSERT_EQUAL_STRING("/d/a", joinPath("/d", "a").c_str());
  TEST_ASSERT_EQUAL_STRING("", joinPath("/d", "..").c_str());
  TEST_ASSERT_EQUAL_STRING("", joinPath("/d", "x/y").c_str());
  TEST_ASSERT_EQUAL_STRING("/", parentOf("/a").c_str());
  TEST_ASSERT_EQUAL_STRING("/a", parentOf("/a/b").c_str());
}

void test_json() {
  TEST_ASSERT_EQUAL_STRING("a\\\"b\\\\c\\u003cs\\u003e\\u0026\\u000a",
                           jsonEscape("a\"b\\c<s>&\n").c_str());
}

void test_disposition() {
  TEST_ASSERT_EQUAL_STRING("attachment; filename=\"a b.txt\"; filename*=UTF-8''a%20b.txt",
                           contentDisposition("a b.txt").c_str());
  std::string d = contentDisposition("é;%.txt");
  TEST_ASSERT_EQUAL_STRING("attachment; filename=\"____.txt\"; filename*=UTF-8''%C3%A9%3B%25.txt",
                           d.c_str());
}

void test_password() {
  TEST_ASSERT_FALSE(isStrongPassword("short"));
  TEST_ASSERT_FALSE(isStrongPassword("CHANGE_ME_TO_A_STRONG_PASSWORD"));
  TEST_ASSERT_FALSE(isStrongPassword("aaaaaaaaaaaaaaa"));
  TEST_ASSERT_FALSE(isStrongPassword("mypassword1234"));
  TEST_ASSERT_FALSE(isStrongPassword(std::string(64, 'x') + "y"));
  TEST_ASSERT_TRUE(isStrongPassword("tq7-Vr2m-Lp9x"));
}

void test_free() {
  TEST_ASSERT_TRUE(fitsInFree(100, 50, 10));
  TEST_ASSERT_TRUE(fitsInFree(100, 90, 10));
  TEST_ASSERT_FALSE(fitsInFree(100, 91, 10));
  TEST_ASSERT_FALSE(fitsInFree(5, 0, 10));
}

void test_tmpname() {
  TEST_ASSERT_EQUAL_STRING("0000000a000000ff.part", tmpName(10, 255).c_str());
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_names); RUN_TEST(test_paths); RUN_TEST(test_join_parent); RUN_TEST(test_json);
  RUN_TEST(test_disposition); RUN_TEST(test_password); RUN_TEST(test_free); RUN_TEST(test_tmpname);
  return UNITY_END();
}
