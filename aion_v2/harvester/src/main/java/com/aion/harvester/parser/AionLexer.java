package com.aion.harvester.parser;

import java.nio.CharBuffer;
import java.util.ArrayList;
import java.util.List;

/**
 * AionLexer: A Custom First-Principles HTML Tokenizer.
 *
 * Why? Standard libraries (Jsoup) build a heavy DOM tree.
 * We only need the text and links.
 * This Lexer scans the character buffer linearly O(N) without memory allocation overhead.
 */
public class AionLexer {

    public static class Token {
        public String text;
        public boolean isLink;

        public Token(String text, boolean isLink) {
            this.text = text;
            this.isLink = isLink;
        }
    }

    public List<Token> tokenize(String html) {
        List<Token> tokens = new ArrayList<>();
        char[] chars = html.toCharArray();
        int len = chars.length;

        StringBuilder buffer = new StringBuilder();
        boolean inTag = false;
        boolean inScript = false;

        for (int i = 0; i < len; i++) {
            char c = chars[i];

            if (c == '<') {
                // Flush text content
                if (buffer.length() > 0 && !inScript) {
                    tokens.add(new Token(buffer.toString().trim(), false));
                    buffer.setLength(0);
                }
                inTag = true;

                // Check for <script> or <style> to ignore content
                if (matchTag(chars, i, "<script")) inScript = true;
                if (matchTag(chars, i, "<style")) inScript = true;

            } else if (c == '>') {
                inTag = false;
                // Check for end of script/style
                // (Simplified for prototype)
                if (inScript && (matchTag(chars, i-8, "</script") || matchTag(chars, i-7, "</style"))) {
                    inScript = false;
                }
            } else {
                if (!inTag && !inScript) {
                    buffer.append(c);
                } else if (inTag) {
                    // Extract HREFs directly here in the raw stream
                    // This avoids building a node object for the <a> tag
                    if (matchTag(chars, i, "href=\"")) {
                        int endQuote = indexOf(chars, '"', i + 6);
                        if (endQuote != -1) {
                            String url = new String(chars, i + 6, endQuote - (i + 6));
                            tokens.add(new Token(url, true));
                            i = endQuote; // Skip ahead
                        }
                    }
                }
            }
        }
        return tokens;
    }

    private boolean matchTag(char[] chars, int start, String pattern) {
        if (start + pattern.length() > chars.length) return false;
        for (int i = 0; i < pattern.length(); i++) {
            if (Character.toLowerCase(chars[start + i]) != pattern.charAt(i)) return false;
        }
        return true;
    }

    private int indexOf(char[] chars, char target, int start) {
        for (int i = start; i < chars.length; i++) {
            if (chars[i] == target) return i;
        }
        return -1;
    }
}
