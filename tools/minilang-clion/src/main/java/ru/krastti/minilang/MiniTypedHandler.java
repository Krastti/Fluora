package ru.krastti.minilang;

import com.intellij.codeInsight.editorActions.TypedHandlerDelegate;
import com.intellij.openapi.editor.Editor;
import com.intellij.openapi.project.Project;
import com.intellij.psi.PsiFile;

public final class MiniTypedHandler extends TypedHandlerDelegate {
  @Override public Result charTyped(char ch, Project project, Editor editor, PsiFile file) {
    if (file.getLanguage() != MiniLanguage.INSTANCE || ch != 'd' && ch != 'e') return Result.CONTINUE;
    var document = editor.getDocument();
    int offset = editor.getCaretModel().getOffset();
    int line = document.getLineNumber(offset);
    int start = document.getLineStartOffset(line);
    var text = document.getCharsSequence();
    String lineText = text.subSequence(start, document.getLineEndOffset(line)).toString();
    String word = lineText.strip();
    if ((!word.equals("end") && !word.equals("otherwise")) || MiniIndent.insideString(text, offset)) return Result.CONTINUE;
    String indent = MiniIndent.matchingIndent(text, start);
    if (indent != null) {
      int previous = MiniIndent.leadingWhitespace(lineText).length();
      document.replaceString(start, start + previous, indent);
      editor.getCaretModel().moveToOffset(offset + indent.length() - previous);
    }
    return Result.CONTINUE;
  }
}
