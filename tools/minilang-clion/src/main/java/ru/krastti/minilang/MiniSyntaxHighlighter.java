package ru.krastti.minilang;

import com.intellij.lexer.Lexer;
import com.intellij.openapi.editor.DefaultLanguageHighlighterColors;
import com.intellij.openapi.editor.HighlighterColors;
import com.intellij.openapi.editor.colors.TextAttributesKey;
import com.intellij.openapi.fileTypes.SyntaxHighlighterBase;
import com.intellij.psi.TokenType;
import com.intellij.psi.tree.IElementType;

public final class MiniSyntaxHighlighter extends SyntaxHighlighterBase {
  @Override public Lexer getHighlightingLexer() { return new MiniLexer(); }

  @Override public TextAttributesKey[] getTokenHighlights(IElementType type) {
    TextAttributesKey color = null;
    if (type == MiniTokens.KEYWORD) color = DefaultLanguageHighlighterColors.KEYWORD;
    else if (type == MiniTokens.STRING) color = DefaultLanguageHighlighterColors.STRING;
    else if (type == MiniTokens.NUMBER) color = DefaultLanguageHighlighterColors.NUMBER;
    else if (type == MiniTokens.OPERATOR) color = DefaultLanguageHighlighterColors.OPERATION_SIGN;
    else if (type == MiniTokens.COMMA) color = DefaultLanguageHighlighterColors.COMMA;
    else if (type == MiniTokens.DOT) color = DefaultLanguageHighlighterColors.DOT;
    else if (type == MiniTokens.LPAREN || type == MiniTokens.RPAREN) color = DefaultLanguageHighlighterColors.PARENTHESES;
    else if (type == MiniTokens.LBRACKET || type == MiniTokens.RBRACKET) color = DefaultLanguageHighlighterColors.BRACKETS;
    else if (type == MiniTokens.LBRACE || type == MiniTokens.RBRACE) color = DefaultLanguageHighlighterColors.BRACES;
    else if (type == TokenType.BAD_CHARACTER) color = HighlighterColors.BAD_CHARACTER;
    return pack(color);
  }
}
