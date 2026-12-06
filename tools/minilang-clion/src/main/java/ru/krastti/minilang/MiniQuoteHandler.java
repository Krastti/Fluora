package ru.krastti.minilang;

import com.intellij.codeInsight.editorActions.SimpleTokenSetQuoteHandler;

public final class MiniQuoteHandler extends SimpleTokenSetQuoteHandler {
  public MiniQuoteHandler() { super(MiniTokens.STRING); }
}
