package ru.krastti.minilang;

import com.intellij.extapi.psi.ASTWrapperPsiElement;
import com.intellij.extapi.psi.PsiFileBase;
import com.intellij.lang.ASTNode;
import com.intellij.lang.ParserDefinition;
import com.intellij.lang.PsiParser;
import com.intellij.lexer.Lexer;
import com.intellij.openapi.fileTypes.FileType;
import com.intellij.openapi.project.Project;
import com.intellij.psi.FileViewProvider;
import com.intellij.psi.PsiElement;
import com.intellij.psi.PsiFile;
import com.intellij.psi.tree.IFileElementType;
import com.intellij.psi.tree.TokenSet;

public final class MiniParserDefinition implements ParserDefinition {
  @Override public Lexer createLexer(Project project) { return new MiniLexer(); }

  @Override public PsiParser createParser(Project project) {
    // Для редакторных функций достаточно дерева токенов без проверки грамматики
    return (root, builder) -> {
      var file = builder.mark();
      while (!builder.eof()) builder.advanceLexer();
      file.done(root);
      return builder.getTreeBuilt();
    };
  }

  @Override public IFileElementType getFileNodeType() { return MiniTokens.FILE; }
  @Override public TokenSet getCommentTokens() { return TokenSet.EMPTY; }
  @Override public TokenSet getStringLiteralElements() { return TokenSet.create(MiniTokens.STRING); }
  @Override public PsiElement createElement(ASTNode node) { return new ASTWrapperPsiElement(node); }

  @Override public PsiFile createFile(FileViewProvider provider) {
    return new PsiFileBase(provider, MiniLanguage.INSTANCE) {
      @Override public FileType getFileType() { return MiniFileType.INSTANCE; }
    };
  }
}
