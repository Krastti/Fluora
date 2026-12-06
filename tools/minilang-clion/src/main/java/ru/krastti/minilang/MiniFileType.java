package ru.krastti.minilang;

import com.intellij.openapi.fileTypes.LanguageFileType;
import javax.swing.Icon;

public final class MiniFileType extends LanguageFileType {
  public static final MiniFileType INSTANCE = new MiniFileType();

  private MiniFileType() {
    super(MiniLanguage.INSTANCE);
  }

  @Override public String getName() { return "MiniLang"; }
  @Override public String getDescription() { return "MiniLang source file"; }
  @Override public String getDefaultExtension() { return "mini"; }
  @Override public Icon getIcon() { return null; }
}
