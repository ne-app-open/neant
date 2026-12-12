// SPDX-License-Identifier: Apache-2.0
// Copyright 2026, Ne.app
// Licensed under the Apache License, Version 2.0 (see LICENSE file)
// Official repository: https://github.com/ne-app-eu/src

#include <gtest/gtest.h>

#include "BaseApiBridge.h"

#include <cstring>
#include <string>

#include "FKrnl.h"

namespace {

constexpr int32_t kEof            = -1;
constexpr char    kClearSequence[] = "\x1b[1;1H\x1b[2J";
constexpr size_t  kCgetsOverhead  = 2;  // s[0] = capacity, s[1] = length.

class ConIOTest : public ::testing::Test {
protected:
	void SetUp() override {
		fkrnl::Reset();
		while (getch() != kEof) {}  // drop a byte cscanf may have pushed back.
		fkrnl::Reset();
	}

	void TearDown() override { fkrnl::Reset(); }
};

/***********************************************************************************/
/// getch / getche.
/***********************************************************************************/

TEST_F(ConIOTest, GetchReturnsNextByteWithoutEcho) {
	fkrnl::SetConsoleInput("xy");

	EXPECT_EQ(getch(), 'x');
	EXPECT_EQ(getch(), 'y');
	EXPECT_EQ(fkrnl::ConsoleOutput(), "") << "getch must not echo";
}

TEST_F(ConIOTest, GetchReturnsHighBytesAsUnsigned) {
	fkrnl::SetConsoleInput("\xE9");

	EXPECT_EQ(getch(), 0xE9) << "bytes >= 0x80 must not come back negative";
}

TEST_F(ConIOTest, GetchReturnsEofWhenInputFails) {
	fkrnl::SetConsoleFails(true);

	EXPECT_EQ(getch(), kEof);
}

TEST_F(ConIOTest, GetcheEchoesByte) {
	fkrnl::SetConsoleInput("q");

	EXPECT_EQ(getche(), 'q');
	EXPECT_EQ(fkrnl::ConsoleOutput(), "q");
}

/***********************************************************************************/
/// cputs / clrscr.
/***********************************************************************************/

TEST_F(ConIOTest, CputsWritesStringAndReturnsLastChar) {
	EXPECT_EQ(cputs("hello"), 'o');
	EXPECT_EQ(fkrnl::ConsoleOutput(), "hello");
}

TEST_F(ConIOTest, CputsOfEmptyStringWritesNothing) {
	EXPECT_EQ(cputs(""), 0);
	EXPECT_EQ(fkrnl::ConsoleOutput(), "");
}

TEST_F(ConIOTest, CputsReturnsEofOnFailureOrNull) {
	EXPECT_EQ(cputs(nullptr), kEof) << "null string";

	fkrnl::SetConsoleFails(true);
	EXPECT_EQ(cputs("x"), kEof) << "write failure";
}

TEST_F(ConIOTest, ClrscrWritesVtClearSequence) {
	clrscr();

	EXPECT_EQ(fkrnl::ConsoleOutput(), kClearSequence);
}

/***********************************************************************************/
/// cgets.
/***********************************************************************************/

TEST_F(ConIOTest, CgetsReadsLineIntoConioLayout) {
	char buf[16 + kCgetsOverhead]{};
	buf[0] = 16;
	fkrnl::SetConsoleInput("hello\r");

	char* str = cgets(buf);

	ASSERT_EQ(str, buf + kCgetsOverhead) << "must return s + 2";
	EXPECT_STREQ(str, "hello");
	EXPECT_EQ(buf[1], 5) << "s[1] must hold the length";
	EXPECT_EQ(fkrnl::ConsoleOutput(), "hello") << "typed characters are echoed";
}

TEST_F(ConIOTest, CgetsStopsAtCapacityMinusTerminator) {
	char buf[4 + kCgetsOverhead]{};
	buf[0] = 4;
	fkrnl::SetConsoleInput("abcdef\r");

	char* str = cgets(buf);

	ASSERT_NE(str, nullptr);
	EXPECT_STREQ(str, "abc") << "s[0] bytes must hold the string and its terminator";
	EXPECT_EQ(buf[1], 3);
}

TEST_F(ConIOTest, CgetsAcceptsLineFeedTerminator) {
	char buf[8 + kCgetsOverhead]{};
	buf[0] = 8;
	fkrnl::SetConsoleInput("ok\n");

	EXPECT_STREQ(cgets(buf), "ok");
}

TEST_F(ConIOTest, CgetsHandlesBackspace) {
	char buf[8 + kCgetsOverhead]{};
	buf[0] = 8;
	fkrnl::SetConsoleInput("abx\bc\r");

	EXPECT_STREQ(cgets(buf), "abc");
	EXPECT_EQ(fkrnl::ConsoleOutput(), "abx\b \bc") << "backspace must erase on screen";
}

TEST_F(ConIOTest, CgetsIgnoresBackspaceOnEmptyLine) {
	char buf[8 + kCgetsOverhead]{};
	buf[0] = 8;
	fkrnl::SetConsoleInput("\bz\r");

	EXPECT_STREQ(cgets(buf), "z");
	EXPECT_EQ(fkrnl::ConsoleOutput(), "z");
}

TEST_F(ConIOTest, CgetsRejectsNullAndZeroCapacity) {
	char buf[kCgetsOverhead]{};

	EXPECT_EQ(cgets(nullptr), nullptr);
	EXPECT_EQ(cgets(buf), nullptr) << "s[0] == 0 leaves no room for the terminator";
}

TEST_F(ConIOTest, CgetsReturnsNullWhenInputFails) {
	char buf[8 + kCgetsOverhead]{};
	buf[0] = 8;
	fkrnl::SetConsoleInput("ab");  // drains before the line ends.

	EXPECT_EQ(cgets(buf), nullptr);
}

/***********************************************************************************/
/// cscanf.
/***********************************************************************************/

TEST_F(ConIOTest, CscanfReadsIntAndString) {
	int  value = 0;
	char word[8]{};
	char fmt[] = "%d %s";
	fkrnl::SetConsoleInput("42 foo\r");

	EXPECT_EQ(cscanf(fmt, &value, word), 2);
	EXPECT_EQ(value, 42);
	EXPECT_STREQ(word, "foo");
	EXPECT_EQ(fkrnl::ConsoleOutput(), "42 foo\r") << "consumed input is echoed";
}

TEST_F(ConIOTest, CscanfReadsNegativeUnsignedAndHex) {
	int      neg = 0;
	unsigned dec = 0, hex = 0;
	char     fmt[] = "%d %u %x";
	fkrnl::SetConsoleInput("-17 300 0xFf\r");

	EXPECT_EQ(cscanf(fmt, &neg, &dec, &hex), 3);
	EXPECT_EQ(neg, -17);
	EXPECT_EQ(dec, 300u);
	EXPECT_EQ(hex, 0xFFu);
}

TEST_F(ConIOTest, CscanfHonorsWidth) {
	int  first = 0, second = 0;
	char word[8]{};
	char fmt[] = "%3d%d %2s";
	fkrnl::SetConsoleInput("12345 abcd\r");

	EXPECT_EQ(cscanf(fmt, &first, &second, word), 3);
	EXPECT_EQ(first, 123);
	EXPECT_EQ(second, 45);
	EXPECT_STREQ(word, "ab");
}

TEST_F(ConIOTest, CscanfReadsCharsWithoutSkippingWhitespace) {
	char pair[2]{};
	char fmt[] = "%2c";
	fkrnl::SetConsoleInput(" x\r");

	EXPECT_EQ(cscanf(fmt, pair), 1);
	EXPECT_EQ(pair[0], ' ');
	EXPECT_EQ(pair[1], 'x');
}

TEST_F(ConIOTest, CscanfMatchesLiteralsAndPercent) {
	int  a = 0, b = 0;
	char fmt[] = "%d%%,%d";
	fkrnl::SetConsoleInput("7%,9\r");

	EXPECT_EQ(cscanf(fmt, &a, &b), 2);
	EXPECT_EQ(a, 7);
	EXPECT_EQ(b, 9);
}

TEST_F(ConIOTest, CscanfSkipsSuppressedAssignment) {
	int  kept = 0;
	char fmt[] = "%*d %d";
	fkrnl::SetConsoleInput("1 2\r");

	EXPECT_EQ(cscanf(fmt, &kept), 1) << "suppressed fields are not counted";
	EXPECT_EQ(kept, 2);
}

TEST_F(ConIOTest, CscanfStopsAtMatchingFailure) {
	int  a = 0, b = 0;
	char fmt[] = "%d %d";
	fkrnl::SetConsoleInput("5 x\r");

	EXPECT_EQ(cscanf(fmt, &a, &b), 1) << "returns fields assigned before the mismatch";
	EXPECT_EQ(a, 5);
	EXPECT_EQ(getch(), 'x') << "the mismatching byte stays unread";
}

TEST_F(ConIOTest, CscanfReturnsEofWhenInputFailsFirst) {
	int  a = 0;
	char fmt[] = "%d";
	fkrnl::SetConsoleFails(true);

	EXPECT_EQ(cscanf(fmt, &a), kEof);
}

TEST_F(ConIOTest, CscanfRejectsNullFormat) {
	EXPECT_EQ(cscanf(nullptr), kEof);
}

}  // namespace

// END
