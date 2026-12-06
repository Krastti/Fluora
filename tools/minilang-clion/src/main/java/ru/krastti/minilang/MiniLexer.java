package ru.krastti.minilang;

import com.intellij.lexer.LexerBase;
import com.intellij.psi.TokenType;
import com.intellij.psi.tree.IElementType;

public final class MiniLexer extends LexerBase {
  private CharSequence buffer = "";
  private int start;
  private int end;
  private int limit;
  private IElementType type;

  @Override public void start(CharSequence text, int startOffset, int endOffset, int initialState) {
    buffer = text;
    start = end = startOffset;
    limit = endOffset;
    advance();
  }

  @Override public int getState() { return 0; }
  @Override public IElementType getTokenType() { return type; }
  @Override public int getTokenStart() { return start; }
  @Override public int getTokenEnd() { return end; }
  @Override public CharSequence getBufferSequence() { return buffer; }
  @Override public int getBufferEnd() { return limit; }

  @Override public void advance() {
    start = end;
    if (start >= limit) {
      type = null;
      return;
    }
    char ch = buffer.charAt(end++);
    if (Character.isWhitespace(ch)) {
      while (end < limit && Character.isWhitespace(buffer.charAt(end))) ++end;
      type = TokenType.WHITE_SPACE;
    } else if (isWordStart(ch)) {
      while (end < limit && (isWordStart(buffer.charAt(end)) || isDigit(buffer.charAt(end)))) ++end;
      type = isKeyword(buffer.subSequence(start, end).toString()) ? MiniTokens.KEYWORD : MiniTokens.IDENTIFIER;
    } else if (isDigit(ch)) {
      while (end < limit && isDigit(buffer.charAt(end))) ++end;
      if (end + 1 < limit && buffer.charAt(end) == '.' && isDigit(buffer.charAt(end + 1))) {
        ++end;
        while (end < limit && isDigit(buffer.charAt(end))) ++end;
      }
      type = MiniTokens.NUMBER;
    } else if (ch == '"') {
      // Незакрытый литерал ограничен строкой, чтобы подсветка следующей строки сохранялась
      while (end < limit && buffer.charAt(end) != '\n' && buffer.charAt(end) != '\r') {
        if (buffer.charAt(end++) == '"') break;
      }
      type = MiniTokens.STRING;
    } else {
      type = switch (ch) {
        case '(' -> MiniTokens.LPAREN;
        case ')' -> MiniTokens.RPAREN;
        case '[' -> MiniTokens.LBRACKET;
        case ']' -> MiniTokens.RBRACKET;
        case '{' -> MiniTokens.LBRACE;
        case '}' -> MiniTokens.RBRACE;
        case ',' -> MiniTokens.COMMA;
        case '.' -> MiniTokens.DOT;
        case '+', '-', '*', '/', '%', '=', '<', '>', '!' -> MiniTokens.OPERATOR;
        default -> TokenType.BAD_CHARACTER;
      };
      if (end < limit && isDoubleOperator(ch, buffer.charAt(end))) ++end;
    }
  }

  private static boolean isDoubleOperator(char first, char second) {
    return switch (first) {
      case '=', '!', '<', '>' -> second == '=';
      case '+' -> second == '+' || second == '=';
      case '-' -> second == '-' || second == '=' || second == '>';
      default -> false;
    };
  }

  private static boolean isWordStart(char ch) {
    return ch >= 'a' && ch <= 'z' || ch >= 'A' && ch <= 'Z' || ch == '_';
  }

  private static boolean isDigit(char ch) { return ch >= '0' && ch <= '9'; }

  public static boolean isKeyword(String word) {
    return switch (word) {
      case "remember", "global", "const", "struct", "print", "when", "otherwise",
          "repeat", "end", "while", "for", "in", "range", "function", "return",
          "using", "break", "continue" -> true;
      default -> false;
    };
  }
}
