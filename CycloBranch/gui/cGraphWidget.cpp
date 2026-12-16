#include "gui/cGraphWidget.h"

#include <QVBoxLayout>
#include <QKeyEvent>
#include <QIcon>


cGraphWidget::cGraphWidget() {
	htmlstring = "";

	setWindowTitle("De Novo Graph");
	setWindowIcon(QIcon(":/images/icons/32.png"));

	layout = new QVBoxLayout();

	textbrowser = new QTextBrowser();
	textbrowser->setReadOnly(true);
	textbrowser->setFont(QFont("Courier", 9));
	textbrowser->setLineWrapMode(QTextEdit::NoWrap);
	textbrowser->setAcceptRichText(true);
	textbrowser->setOpenExternalLinks(true);

	layout->addWidget(textbrowser);

	setLayout(layout);

	resize(defaultwinsizex, defaultwinsizey);
}


cGraphWidget::~cGraphWidget() {
	delete textbrowser;

	delete layout;
}


void cGraphWidget::setHTML(string html, bool reportisomers) {
	htmlstring = html;
	updateView(reportisomers);
}


string cGraphWidget::getHTML() {
	return htmlstring;
}


void cGraphWidget::updateView(bool reportisomers) {
	string html = htmlstring;
	if (!reportisomers) {
		stripIsomers(html);
	}
	textbrowser->setHtml(html.c_str());
}


void cGraphWidget::closeEvent(QCloseEvent *event) {
	hide();
	event->accept();
}


void cGraphWidget::keyPressEvent(QKeyEvent *event) {
    if (event->key() == Qt::Key_Escape) {
		hide();
    }

	if (event->key() == Qt::Key_F1) {
		#if OS_TYPE == WIN
			QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo("docs/html/mainwindow.html").absoluteFilePath()));
		#else
			QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(installdir + "docs/html/mainwindow.html").absoluteFilePath()));
		#endif
	}

	event->accept();
}

