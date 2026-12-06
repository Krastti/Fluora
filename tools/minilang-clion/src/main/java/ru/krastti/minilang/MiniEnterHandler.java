package ru.krastti.minilang;

import com.intellij.codeInsight.editorActions.enter.EnterHandlerDelegate;
import com.intellij.openapi.actionSystem.DataContext;
import com.intellij.openapi.editor.Editor;
import com.intellij.openapi.editor.actionSystem.EditorActionHandler;
import com.intellij.openapi.util.Ref;
import com.intellij.psi.PsiFile;

public final class MiniEnterHandler implements EnterHandlerDelegate {
  @Override public Result preprocessEnter(PsiFile file, Editor editor, Ref<Integer> caretOffset,
      Ref<Integer> caretAdvance, DataContext context, EditorActionHandler originalHandler) {
    if (file.getLanguage() != MiniLanguage.INSTANCE || editor.getSelectionModel().hasSelection()) return Result.Continue;
    var document = editor.getDocument();
    int offset = caretOffset.get();
    var text = document.getCharsSequence();
    if (MiniIndent.insideString(text, offset)) return Result.Continue;
    int lineStart = document.getLineStartOffset(document.getLineNumber(offset));
    String prefix = text.subSequence(lineStart, offset).toString();
    String word = prefix.strip();
    if (word.equals("end") || word.equals("otherwise")) {
      String aligned = MiniIndent.matchingIndent(text, lineStart);
      if (aligned != null) {
        int oldSize = MiniIndent.leadingWhitespace(prefix).length();
        document.replaceString(lineStart, lineStart + oldSize, aligned);
        offset += aligned.length() - oldSize;
        prefix = aligned + prefix.substring(oldSize);
      }
    }
    String indent = MiniIndent.afterLine(prefix);
    text = document.getCharsSequence();
    String suffix = text.subSequence(offset, document.getLineEndOffset(document.getLineNumber(offset))).toString();
    boolean betweenPair = offset > 0 && offset < text.length()
        && ("()".equals("" + text.charAt(offset - 1) + text.charAt(offset))
        || "[]".equals("" + text.charAt(offset - 1) + text.charAt(offset))
        || "{}".equals("" + text.charAt(offset - 1) + text.charAt(offset)));
    String tail = "";
    if (betweenPair) {
      tail = "\n" + MiniIndent.leadingWhitespace(prefix);
      indent += "  ";
    } else if (suffix.strip().equals("end") && !indent.equals(MiniIndent.leadingWhitespace(prefix))) {
      tail = "\n" + MiniIndent.leadingWhitespace(prefix);
    }
    document.insertString(offset, "\n" + indent + tail);
    editor.getCaretModel().moveToOffset(offset + 1 + indent.length());
    editor.getScrollingModel().scrollToCaret(com.intellij.openapi.editor.ScrollType.RELATIVE);
    return Result.Stop;
  }
}
