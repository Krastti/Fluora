package ru.krastti.minilang;

import com.intellij.lang.BracePair;
import com.intellij.lang.PairedBraceMatcher;
import com.intellij.psi.PsiFile;
import com.intellij.psi.tree.IElementType;

public final class MiniBraceMatcher implements PairedBraceMatcher {
  @Override public BracePair[] getPairs() {
    return new BracePair[] {
      new BracePair(MiniTokens.LPAREN, MiniTokens.RPAREN, false),
      new BracePair(MiniTokens.LBRACKET, MiniTokens.RBRACKET, false),
      new BracePair(MiniTokens.LBRACE, MiniTokens.RBRACE, false)
    };
  }

  @Override public boolean isPairedBracesAllowedBeforeType(IElementType left, IElementType next) {
    return next == null || next == com.intellij.psi.TokenType.WHITE_SPACE
        || next == MiniTokens.RPAREN || next == MiniTokens.RBRACKET
        || next == MiniTokens.RBRACE || next == MiniTokens.COMMA;
  }

  @Override public int getCodeConstructStart(PsiFile file, int openingOffset) { return openingOffset; }
}
