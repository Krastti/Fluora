package ru.krastti.minilang;

import com.intellij.lang.Language;

public final class MiniLanguage extends Language {
  public static final MiniLanguage INSTANCE = new MiniLanguage();

  @Override public String getDisplayName() { return "Fluora"; }

  private MiniLanguage() {
    super("MiniLang");
  }
}
