#include "gui/cWikiDataSearchWidget.h"

#include <QVBoxLayout>
#include <QKeyEvent>
#include <QIcon>


cFindDialogForWikidataSearchWidget::cFindDialogForWikidataSearchWidget(QWidget* parent) {
	this->parent = parent;

	searchline = new QLineEdit();
	searchbutton = new QPushButton("Find");
	connect(searchbutton, SIGNAL(released()), this, SLOT(findAll()));

	matchcase = new QCheckBox();
	matchwholeword = new QCheckBox();

	searchbox = new QHBoxLayout();
	searchbox->addWidget(searchline);
	searchbox->addWidget(searchbutton);

	formlayout = new QFormLayout();
	formlayout->addRow("Find what: ", searchbox);
	formlayout->addRow("Match case: ", matchcase);
	formlayout->addRow("Match whole word: ", matchwholeword);

	setLayout(formlayout);
	setWindowTitle("Find Text");
	setMinimumSize(400, 50);
}


cFindDialogForWikidataSearchWidget::~cFindDialogForWikidataSearchWidget() {
	delete searchline;
	delete searchbutton;
	delete searchbox;

	delete matchcase;
	delete matchwholeword;

	delete formlayout;
}


void cFindDialogForWikidataSearchWidget::findAll() {
	close();

	QTextDocument::FindFlags flags = 0;

	if (matchcase->isChecked()) {
		flags |= QTextDocument::FindCaseSensitively;
	}

	if (matchwholeword->isChecked()) {
		flags |= QTextDocument::FindWholeWords;
	}

	((cWikidataSearchWidget*)parent)->findAll(searchline->text(), flags);
}


cWikidataSearchWidget::cWikidataSearchWidget() {
	htmlstring = "";

	setWindowTitle("Search Wikidata...");
	setWindowIcon(QIcon(":/images/icons/searchw.png"));

	menuBar = new QMenuBar(this);
	menuBar->setNativeMenuBar(false);
	menuFile = new QMenu(tr("&File"), this);
	menuFind = new QMenu(tr("Fin&d"), this);
	menuHelp = new QMenu(tr("&Help"), this);

	toolbarFile = addToolBar(tr("File"));

	actionCloseWindow = new QAction(QIcon(":/images/icons/33.png"), tr("&Close"), this);
	actionCloseWindow->setShortcut(QKeySequence(Qt::Key_Escape));
	actionCloseWindow->setToolTip("Close (Esc)");
	toolbarFile->addAction(actionCloseWindow);
	connect(actionCloseWindow, SIGNAL(triggered()), this, SLOT(closeWindow()));


	toolbarFind = addToolBar(tr("Find"));

	actionFind = new QAction(QIcon(":/images/icons/65.png"), tr("&Find Text"), this);
	actionFind->setShortcut(QKeySequence(Qt::CTRL + Qt::Key_F));
	actionFind->setToolTip("Find Text (Ctrl + F)");
	toolbarFind->addAction(actionFind);
	connect(actionFind, SIGNAL(triggered()), this, SLOT(openFindDialog()));

	actionPrevious = new QAction(QIcon(":/images/icons/56.png"), tr("Find &Previous"), this);
	actionPrevious->setShortcut(QKeySequence(Qt::CTRL + Qt::Key_1));
	actionPrevious->setToolTip("Find Previous (Ctrl + 1)");
	toolbarFind->addAction(actionPrevious);
	connect(actionPrevious, SIGNAL(triggered()), this, SLOT(movePrevious()));
	actionPrevious->setDisabled(true);

	actionNext = new QAction(QIcon(":/images/icons/57.png"), tr("Find &Next"), this);
	actionNext->setShortcut(QKeySequence(Qt::CTRL + Qt::Key_2));
	actionNext->setToolTip("Find Next (Ctrl + 2)");
	toolbarFind->addAction(actionNext);
	connect(actionNext, SIGNAL(triggered()), this, SLOT(moveNext()));
	actionNext->setDisabled(true);


	toolbarHelp = addToolBar(tr("Help"));

	actionHTMLDocumentation = new QAction(QIcon(":/images/icons/3.png"), tr("&HTML Documentation"), this);
	actionHTMLDocumentation->setShortcut(QKeySequence(Qt::Key_F1));
	actionHTMLDocumentation->setToolTip("Show HTML Documentation (F1)");
	toolbarHelp->addAction(actionHTMLDocumentation);
	connect(actionHTMLDocumentation, SIGNAL(triggered()), this, SLOT(showHTMLDocumentation()));

	widget = new QWidget();
	layout = new QVBoxLayout();

	textbrowser = new QTextBrowser();
	textbrowser->setReadOnly(true);
	textbrowser->setFont(QFont("Courier", 9));
	textbrowser->setLineWrapMode(QTextEdit::NoWrap);
	textbrowser->setAcceptRichText(true);
	textbrowser->setOpenExternalLinks(true);

	layout->setContentsMargins(10, 10, 10, 10);
	layout->addWidget(textbrowser);

	widget->setLayout(layout);

	setCentralWidget(widget);

	menuFile->addAction(actionCloseWindow);

	menuFind->addAction(actionFind);
	menuFind->addAction(actionPrevious);
	menuFind->addAction(actionNext);

	menuHelp->addAction(actionHTMLDocumentation);

	menuBar->addMenu(menuFile);
	menuBar->addMenu(menuFind);
	menuBar->addMenu(menuHelp);

	setMenuBar(menuBar);

	finddialog = new cFindDialogForWikidataSearchWidget(this);

	resize(defaultwinsizex, defaultwinsizey);
}


cWikidataSearchWidget::~cWikidataSearchWidget() {
	delete textbrowser;
    delete layout;
	delete widget;

	delete finddialog;

	delete actionCloseWindow;
	delete actionFind;
	delete actionPrevious;
	delete actionNext;
	delete actionHTMLDocumentation;
	
	delete menuFile;
	delete menuFind;
	delete menuHelp;

	delete menuBar;
}


void cWikidataSearchWidget::findAll(const QString& str, QTextDocument::FindFlags opt, bool errormessage) {
	currentfinditem = 0;

	QList<QTextEdit::ExtraSelection> extraSelections;
	QColor color = QColor(Qt::yellow);

	textbrowser->moveCursor(QTextCursor::Start);

	while (textbrowser->find(str, opt)) {
		QTextEdit::ExtraSelection extra;
		extra.format.setBackground(color);

		extra.cursor = textbrowser->textCursor();
		extraSelections.append(extra);
	}

	textbrowser->setExtraSelections(extraSelections);

	if (textbrowser->extraSelections().size() == 0) {
		actionPrevious->setDisabled(true);
		actionNext->setDisabled(true);

		if (errormessage) {
			QMessageBox msgBox;
			QString errstr = "No results were found.";
			msgBox.setWindowTitle("Find Text");
			msgBox.setText(errstr);
			msgBox.exec();
		}
	}
	else {
		actionPrevious->setDisabled(false);
		actionNext->setDisabled(false);
	}

	// order changed because of setFocus()
	if (textbrowser->extraSelections().size() > 0) {
		textbrowser->setFocus();
		textbrowser->setTextCursor(textbrowser->extraSelections().at(0).cursor);
	}
}


void cWikidataSearchWidget::setHTML(string html) {
	htmlstring = html;
	textbrowser->setHtml(html.c_str());

	findAll("", 0, false);
}


string cWikidataSearchWidget::getHTML() {
	return htmlstring;
}


void cWikidataSearchWidget::closeEvent(QCloseEvent *event) {
	hide();
	event->accept();
}


void cWikidataSearchWidget::keyPressEvent(QKeyEvent *event) {
    if (event->key() == Qt::Key_Escape) {
		hide();
    }

	if (event->key() == Qt::Key_F1) {
		#if OS_TYPE == WIN
			QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo("docs/html/annotatedfeatures.html").absoluteFilePath()));
		#else
			QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(installdir + "docs/html/annotatedfeatures.html").absoluteFilePath()));
		#endif
	}

	event->accept();
}


void cWikidataSearchWidget::openFindDialog() {
	finddialog->exec();
}


void cWikidataSearchWidget::movePrevious() {
	int count = textbrowser->extraSelections().size();
	currentfinditem = (currentfinditem + count - 1) % count;

	textbrowser->setFocus();
	textbrowser->setTextCursor(textbrowser->extraSelections().at(currentfinditem).cursor);
}


void cWikidataSearchWidget::moveNext() {
	int count = textbrowser->extraSelections().size();
	currentfinditem = (currentfinditem + 1) % count;

	textbrowser->setFocus();
	textbrowser->setTextCursor(textbrowser->extraSelections().at(currentfinditem).cursor);
}


void cWikidataSearchWidget::closeWindow() {
	hide();
}


void cWikidataSearchWidget::showHTMLDocumentation() {
	#if OS_TYPE == WIN
		QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo("docs/html/annotatedfeatures.html").absoluteFilePath()));
	#else
		QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(installdir + "docs/html/annotatedfeatures.html").absoluteFilePath()));
	#endif
}
