package ru.krastti.minilang;

import com.intellij.codeInsight.template.TemplateActionContext;
import com.intellij.codeInsight.template.TemplateContextType;

public final class MiniTemplateContext extends TemplateContextType {
  public MiniTemplateContext() { super("MiniLang"); }

  @Override public boolean isInContext(TemplateActionContext context) {
    var file = context.getFile();
    if (file.getLanguage() != MiniLanguage.INSTANCE) return false;
    var text = file.getViewProvider().getContents();
    int offset = context.getStartOffset();
    if (MiniIndent.insideString(text, offset)) return false;
    int start = offset;
    while (start > 0 && text.charAt(start - 1) != '\n' && text.charAt(start - 1) != '\r') --start;
    String prefix = text.subSequence(start, offset).toString().strip();
    return prefix.isEmpty() || prefix.equals("when") || prefix.equals("for") || prefix.equals("function");
  }
}
