/**
	\file cAISettingsDialog.h
	\brief The implementation of AI settings dialog.
*/


#ifndef _CAISETTINGSDIALOG_H
#define _CAISETTINGSDIALOG_H

#include <QWidget>
#include <QDialog>
#include <QComboBox>
#include <QLineEdit>
#include <QVBoxLayout>
#include <QFormLayout>
#include <QDialogButtonBox>
#include <QMessageBox>
#include <QTextEdit>
#include <QPushButton>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QEventLoop>
#include <QProgressDialog>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QInputDialog>
#include "core/utilities.h"
#include "core/cGlobalPreferences.h"
#include "gui/cEventFilter.h"


/**
	\brief AI provider.
*/
enum eProvider {
	openrouter = 0,
	groq = 1,
	google = 2,
	openai = 3,
	manual = 4
};


/**
	\brief The widget representing the AI settings dialog.
*/
class cAISettingsDialog : public QDialog {

	Q_OBJECT

public:

	/**
		\brief The constructor.
		\param globalpreferences global preferences of the application
		\param parent pointer to a parent widget
	*/ 
	cAISettingsDialog(cGlobalPreferences* globalpreferences, QWidget* parent = (QWidget *)0);


	/**
		\brief The destructor.
	*/ 
	~cAISettingsDialog();


	/**
		\brief Get query type.
	*/
	int getQueryType();


	/**
		\brief Get provider.
	*/
	eProvider getProvider();


	/**
		\brief Get endpoint.
	*/
	string getEndpoint();


	/**
		\brief Get key.
	*/
	string getKey();


	/**
		\brief Get model.
	*/
	string getModel();


	/**
		\brief Get prompt.
	*/
	string getPrompt();


	/**
		\brief Get manual response.
	*/
	string getManualResponse();


	/**
		\brief Set formulas.
		\param formulas input set of molecular formulas
	*/
	void setFormulas(set<string>& formulas);


	/**
		\brief Apply new global preferences.
	*/
	void applyGlobalPreferences();


private:

	QWidget* parent;

	cGlobalPreferences* globalpreferences;

	QComboBox* querytype;
	QComboBox* provider;
	QLineEdit* endpoint;
	QLineEdit* key;

	QLineEdit* model;
	QPushButton* modelbutton;
	QHBoxLayout* modellayout;
	QWidget* modelwidget;

	QTextEdit* prompt;
	QTextEdit* response;

	QDialogButtonBox* buttons;

	QFormLayout* formlayout;

	QVBoxLayout* mainlayout;

	set<string> formulas;

	QStringList openroutermodels;
	QStringList groqmodels;
	QStringList googlemodels;
	QStringList openaimodels;

private slots:

	void accept();

	void reject();

	void setEndPoint(int index);

	void setPrompt(int index);

	void selectModel();

};

#endif

