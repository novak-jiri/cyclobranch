/**
	\file cAISearchWidget.h
	\brief The implementation of the dialog AI search widget.
*/


#ifndef _CAISEARCHWIDGET_H
#define _CAISEARCHWIDGET_H

#include <QWidget>
#include <QDesktopServices>
#include <QToolBar>
#include <QMenuBar>
#include <QMenu>
#include <QUrl>
#include <QFileInfo>
#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QtConcurrent>
#include <QApplication>
#include <QThreadPool>
#include <QTextBrowser>
#include <QMainWindow>
#include <QDialog>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QLineEdit>
#include <QCheckBox>
#include <QPushButton>
#include <QTextDocument>
#include <QMessageBox>

#include "core/utilities.h"


// forward declaration
class QTextBrowser;
class QVBoxLayout;


/**
	\brief The implementation of a find dialog for cAISearchWidget.
*/
class cFindDialogForAISearchWidget : public QDialog
{
	Q_OBJECT

private:

	QWidget* parent;

	QHBoxLayout* searchbox;

	QFormLayout* formlayout;
	QLineEdit* searchline;
	QPushButton* searchbutton;
	QCheckBox* matchcase;
	QCheckBox* matchwholeword;

public:


	/**
		\brief The constructor.
		\param parent pointer to a parent widget
	*/
	cFindDialogForAISearchWidget(QWidget* parent = (QWidget*)0);


	/**
		\brief The destructor.
	*/
	~cFindDialogForAISearchWidget();


private slots:


	void findAll();

};


/**
	\brief The widget representing the AI search widget.
*/
class cAISearchWidget : public QMainWindow
{
	Q_OBJECT

public:


	/**
		\brief The constructor.
	*/ 
	cAISearchWidget();


	/**
		\brief The destructor.
	*/ 
	~cAISearchWidget();


	/**
		\brief Find all occurrences of \a str and highlight them.
		\param str search string
		\param opt search options
		\param errormessage if true, an error message in a popup window is shown when no results are matched
	*/
	void findAll(const QString& str, QTextDocument::FindFlags opt = 0, bool errormessage = true);


	/**
		\brief Set the HTML text into the widget.
		\param html string with the HTML text
	*/ 
	void setHTML(string html);


	/**
		\brief Get the HTML text from the widget.
		\retval string HTML string
	*/ 
	string getHTML();


	/**
		\brief Handle the window close event.
		\param event pointer to QCloseEvent
	*/ 
	void closeEvent(QCloseEvent *event);


	/**
		\brief Store the content into an output stream.
		\param os an output stream
	*/ 
	template <typename TOFStream> void store(TOFStream& os) {
		storeString(htmlstring, os);
	}


	/**
		\brief Load the content from an input stream.
		\param is an input stream
	*/ 
	template <typename TIFStream> void load(TIFStream& is) {
		loadString(htmlstring, is);
		textbrowser->setHtml(htmlstring.c_str());
	}


private:

	QWidget* widget;
	QVBoxLayout* layout;
	QTextBrowser* textbrowser;
	string htmlstring;

	QMenuBar* menuBar;
	QMenu* menuFile;
	QMenu* menuFind;
	QMenu* menuHelp;

	QToolBar* toolbarFile;
	QToolBar* toolbarFind;
	QToolBar* toolbarHelp;

	QAction* actionCloseWindow;
	QAction* actionFind;
	QAction* actionPrevious;
	QAction* actionNext;
	QAction* actionHTMLDocumentation;

	cFindDialogForAISearchWidget* finddialog;
	int currentfinditem;


protected:


	/**
		\brief Handle a key press event.
		\param event pointer to QKeyEvent
	*/ 
	void keyPressEvent(QKeyEvent *event);


private slots:


	void openFindDialog();


	void movePrevious();


	void moveNext();


	void closeWindow();


	void showHTMLDocumentation();

};


#endif

