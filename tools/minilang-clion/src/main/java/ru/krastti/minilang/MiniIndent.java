package ru.krastti.minilang;

import com.intellij.psi.TokenType;
import java.util.ArrayDeque;

public final class MiniIndent {
  private MiniIndent() {}

  public static String leadingWhitespace(CharSequence line) {
    int end = 0;
    while (end < line.length() && (line.charAt(end) == ' ' || line.charAt(end) == '\t')) ++end;
    return line.subSequence(0, end).toString();
  }

  public static boolean insideString(CharSequence text, int offset) {
    MiniLexer lexer = new MiniLexer();
    lexer.start(text);
    while (lexer.getTokenType() != null && lexer.getTokenStart() < offset) {
      if (lexer.getTokenType() == MiniTokens.STRING) {
        int end = lexer.getTokenEnd();
        boolean closed = end - lexer.getTokenStart() > 1 && text.charAt(end - 1) == '"';
        if (offset < end || offset == end && !closed) return true;
      }
      lexer.advance();
    }
    return false;
  }

  public static String afterLine(CharSequence line) {
    String leading = leadingWhitespace(line);
    MiniLexer lexer = new MiniLexer();
    lexer.start(line);
    while (lexer.getTokenType() == TokenType.WHITE_SPACE) lexer.advance();
    if (lexer.getTokenType() == null) return leading;
    String first = lexer.getTokenText();
    if (!isOpener(first) && !"otherwise".equals(first)) return leading;
    while (lexer.getTokenType() != null) {
      if (lexer.getTokenType() == MiniTokens.KEYWORD && "end".equals(lexer.getTokenText())) return leading;
      lexer.advance();
    }
    return leading + "  ";
  }

  // Запоминаем отступ начала блока, а не вычисляем его из отступа последней инструкции
  public static String matchingIndent(CharSequence text, int lineStart) {
    var blocks = new ArrayDeque<String>();
    MiniLexer lexer = new MiniLexer();
    lexer.start(text, 0, lineStart, 0);
    int currentLineStart = 0;
    boolean firstToken = true;
    while (lexer.getTokenType() != null) {
      if (lexer.getTokenType() == TokenType.WHITE_SPACE) {
        for (int i = lexer.getTokenStart(); i < lexer.getTokenEnd(); ++i) {
          if (text.charAt(i) == '\n' || text.charAt(i) == '\r') {
            currentLineStart = i + 1;
            firstToken = true;
          }
        }
      } else {
        String word = lexer.getTokenText();
        if (lexer.getTokenType() == MiniTokens.KEYWORD) {
          if (firstToken && isOpener(word)) {
            blocks.push(leadingWhitespace(text.subSequence(currentLineStart, lexer.getTokenStart())));
          } else if ("end".equals(word) && !blocks.isEmpty()) {
            blocks.pop();
          }
        }
        firstToken = false;
      }
      lexer.advance();
    }
    return blocks.peek();
  }

  private static boolean isOpener(String word) {
    return switch (word) {
      case "when", "for", "repeat", "function", "struct" -> true;
      default -> false;
    };
  }
}
