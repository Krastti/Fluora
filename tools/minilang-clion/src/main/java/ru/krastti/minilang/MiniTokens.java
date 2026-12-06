package ru.krastti.minilang;

import com.intellij.psi.tree.IElementType;
import com.intellij.psi.tree.IFileElementType;

public final class MiniTokens {
  public static final IFileElementType FILE = new IFileElementType(MiniLanguage.INSTANCE);
  public static final IElementType KEYWORD = token("KEYWORD");
  public static final IElementType IDENTIFIER = token("IDENTIFIER");
  public static final IElementType NUMBER = token("NUMBER");
  public static final IElementType STRING = token("STRING");
  public static final IElementType OPERATOR = token("OPERATOR");
  public static final IElementType COMMA = token("COMMA");
  public static final IElementType DOT = token("DOT");
  public static final IElementType LPAREN = token("LPAREN");
  public static final IElementType RPAREN = token("RPAREN");
  public static final IElementType LBRACKET = token("LBRACKET");
  public static final IElementType RBRACKET = token("RBRACKET");
  public static final IElementType LBRACE = token("LBRACE");
  public static final IElementType RBRACE = token("RBRACE");

  private MiniTokens() {}
  private static IElementType token(String name) {
    return new IElementType(name, MiniLanguage.INSTANCE);
  }
}
