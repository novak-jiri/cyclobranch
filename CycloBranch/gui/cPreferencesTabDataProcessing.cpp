#include "gui/cPreferencesTabDataProcessing.h"


cPreferencesTabDataProcessing::cPreferencesTabDataProcessing(cGlobalPreferences& globalpreferences, QWidget *parent) : QWidget(parent) {
	gridlayout = new QGridLayout();

	labellinebafprocessingmethod = new QLabel("Line Data Converter (*.baf) : ");
	comboboxlinebafprocessingmethod = new QComboBox();
	comboboxlinebafprocessingmethod->addItem("CompassXport");
	comboboxlinebafprocessingmethod->addItem("CompassXtract");
	comboboxlinebafprocessingmethod->addItem("Default");
	comboboxlinebafprocessingmethod->setCurrentIndex(globalpreferences.linebafprocessingmethod);
	gridlayout->addWidget(labellinebafprocessingmethod, 0, 0);
	gridlayout->addWidget(comboboxlinebafprocessingmethod, 0, 1);

	labelprofilebafprocessingmethod = new QLabel("Profile Data Converter (*.baf) : ");
	comboboxprofilebafprocessingmethod = new QComboBox();
	comboboxprofilebafprocessingmethod->addItem("CompassXport");
	comboboxprofilebafprocessingmethod->addItem("CompassXtract");
	comboboxprofilebafprocessingmethod->addItem("Default");
	comboboxprofilebafprocessingmethod->setCurrentIndex(globalpreferences.profilebafprocessingmethod);
	gridlayout->addWidget(labelprofilebafprocessingmethod, 1, 0);
	gridlayout->addWidget(comboboxprofilebafprocessingmethod, 1, 1);

	labelpubchemsparqlendpoint = new QLabel("PubChem SPARQL Endpoint (custom) : ");
	lineeditpubchemsparqlendpoint = new QLineEdit();
	lineeditpubchemsparqlendpoint->setText(globalpreferences.pubchemsparqlendpoint);
	gridlayout->addWidget(labelpubchemsparqlendpoint, 2, 0);
	gridlayout->addWidget(lineeditpubchemsparqlendpoint, 2, 1);

	labelopenrouterapiendpoint = new QLabel("OpenRouter API Endpoint : ");
	lineeditopenrouterapiendpoint = new QLineEdit();
	lineeditopenrouterapiendpoint->setText(globalpreferences.openrouterapiendpoint);
	gridlayout->addWidget(labelopenrouterapiendpoint, 3, 0);
	gridlayout->addWidget(lineeditopenrouterapiendpoint, 3, 1);

	labelopenrouterkey = new QLabel("OpenRouter API Key : ");
	lineeditopenrouterkey = new QLineEdit();
	lineeditopenrouterkey->setText(globalpreferences.openrouterkey);
	gridlayout->addWidget(labelopenrouterkey, 4, 0);
	gridlayout->addWidget(lineeditopenrouterkey, 4, 1);

	labelopenroutermodel = new QLabel("OpenRouter Model : ");
	lineeditopenroutermodel = new QLineEdit();
	lineeditopenroutermodel->setText(globalpreferences.openroutermodel);
	gridlayout->addWidget(labelopenroutermodel, 5, 0);
	gridlayout->addWidget(lineeditopenroutermodel, 5, 1);

	labelgroqapiendpoint = new QLabel("Groq API Endpoint : ");
	lineeditgroqapiendpoint = new QLineEdit();
	lineeditgroqapiendpoint->setText(globalpreferences.groqapiendpoint);
	gridlayout->addWidget(labelgroqapiendpoint, 6, 0);
	gridlayout->addWidget(lineeditgroqapiendpoint, 6, 1);

	labelgroqkey = new QLabel("Groq API Key : ");
	lineeditgroqkey = new QLineEdit();
	lineeditgroqkey->setText(globalpreferences.groqkey);
	gridlayout->addWidget(labelgroqkey, 7, 0);
	gridlayout->addWidget(lineeditgroqkey, 7, 1);

	labelgroqmodel = new QLabel("Groq Model : ");
	lineeditgroqmodel = new QLineEdit();
	lineeditgroqmodel->setText(globalpreferences.groqmodel);
	gridlayout->addWidget(labelgroqmodel, 8, 0);
	gridlayout->addWidget(lineeditgroqmodel, 8, 1);

	labelgoogleapiendpoint = new QLabel("Google API Endpoint : ");
	lineeditgoogleapiendpoint = new QLineEdit();
	lineeditgoogleapiendpoint->setText(globalpreferences.googleapiendpoint);
	gridlayout->addWidget(labelgoogleapiendpoint, 9, 0);
	gridlayout->addWidget(lineeditgoogleapiendpoint, 9, 1);

	labelgooglekey = new QLabel("Google API Key : ");
	lineeditgooglekey = new QLineEdit();
	lineeditgooglekey->setText(globalpreferences.googlekey);
	gridlayout->addWidget(labelgooglekey, 10, 0);
	gridlayout->addWidget(lineeditgooglekey, 10, 1);

	labelgooglemodel = new QLabel("Google Model : ");
	lineeditgooglemodel = new QLineEdit();
	lineeditgooglemodel->setText(globalpreferences.googlemodel);
	gridlayout->addWidget(labelgooglemodel, 11, 0);
	gridlayout->addWidget(lineeditgooglemodel, 11, 1);

	labelopenaiapiendpoint = new QLabel("OpenAI API Endpoint : ");
	lineeditopenaiapiendpoint = new QLineEdit();
	lineeditopenaiapiendpoint->setText(globalpreferences.openaiapiendpoint);
	gridlayout->addWidget(labelopenaiapiendpoint, 12, 0);
	gridlayout->addWidget(lineeditopenaiapiendpoint, 12, 1);

	labelopenaikey = new QLabel("OpenAI API Key : ");
	lineeditopenaikey = new QLineEdit();
	lineeditopenaikey->setText(globalpreferences.openaikey);
	gridlayout->addWidget(labelopenaikey, 13, 0);
	gridlayout->addWidget(lineeditopenaikey, 13, 1);

	labelopenaimodel = new QLabel("OpenAI Model : ");
	lineeditopenaimodel = new QLineEdit();
	lineeditopenaimodel->setText(globalpreferences.openaimodel);
	gridlayout->addWidget(labelopenaimodel, 14, 0);
	gridlayout->addWidget(lineeditopenaimodel, 14, 1);

	labelnamesprompt = new QLabel("Compound Names Prompt : ");
	texteditnamesprompt = new QTextEdit();
	texteditnamesprompt->setText(globalpreferences.namesprompt);
	gridlayout->addWidget(labelnamesprompt, 15, 0);
	gridlayout->addWidget(texteditnamesprompt, 15, 1);

	labelorganismsprompt = new QLabel("Producing Organisms Prompt : ");
	texteditorganismsprompt = new QTextEdit();
	texteditorganismsprompt->setText(globalpreferences.organismsprompt);
	gridlayout->addWidget(labelorganismsprompt, 16, 0);
	gridlayout->addWidget(texteditorganismsprompt, 16, 1);

	labelbiologicalfunctionprompt = new QLabel("Biological Function Prompt : ");
	texteditbiologicalfunctionprompt = new QTextEdit();
	texteditbiologicalfunctionprompt->setText(globalpreferences.biologicalfunctionprompt);
	gridlayout->addWidget(labelbiologicalfunctionprompt, 17, 0);
	gridlayout->addWidget(texteditbiologicalfunctionprompt, 17, 1);

	labelrawdataprocessingmethod = new QLabel("Peak Picking (non-vendor's file formats) : ");
	comboboxrawdataprocessingmethod = new QComboBox();
	comboboxrawdataprocessingmethod->addItem("OpenMS");
	comboboxrawdataprocessingmethod->addItem("Custom");
	//comboboxrawdataprocessingmethod->setCurrentIndex(globalpreferences.rawdataprocessingmethod);
	//gridlayout->addWidget(labelrawdataprocessingmethod, 18, 0);
	//gridlayout->addWidget(comboboxrawdataprocessingmethod, 18, 1);

	gridlayoutwidget = new QWidget();
	gridlayoutwidget->setLayout(gridlayout);

	defaultbutton = new QPushButton("Default");
	hlayout = new QHBoxLayout();
	hlayout->addWidget(defaultbutton);
	hlayout->addStretch(1);
	hwidget = new QWidget();
	hwidget->setLayout(hlayout);

	mainlayout = new QVBoxLayout();
	mainlayout->addWidget(gridlayoutwidget);
	mainlayout->addWidget(hwidget);
	mainlayout->addStretch(1);

	setLayout(mainlayout);

	connect(defaultbutton, SIGNAL(released()), this, SLOT(defaultButtonReleased()));
}


void cPreferencesTabDataProcessing::setPreferences(cGlobalPreferences& globalpreferences) {
	globalpreferences.linebafprocessingmethod = comboboxlinebafprocessingmethod->currentIndex();
	globalpreferences.profilebafprocessingmethod = comboboxprofilebafprocessingmethod->currentIndex();

	globalpreferences.pubchemsparqlendpoint = lineeditpubchemsparqlendpoint->text();

	globalpreferences.openrouterapiendpoint = lineeditopenrouterapiendpoint->text();
	globalpreferences.openrouterkey = lineeditopenrouterkey->text();
	globalpreferences.openroutermodel = lineeditopenroutermodel->text();

	globalpreferences.groqapiendpoint = lineeditgroqapiendpoint->text();
	globalpreferences.groqkey = lineeditgroqkey->text();
	globalpreferences.groqmodel = lineeditgroqmodel->text();

	globalpreferences.googleapiendpoint = lineeditgoogleapiendpoint->text();
	globalpreferences.googlekey = lineeditgooglekey->text();
	globalpreferences.googlemodel = lineeditgooglemodel->text();

	globalpreferences.openaiapiendpoint = lineeditopenaiapiendpoint->text();
	globalpreferences.openaikey = lineeditopenaikey->text();
	globalpreferences.openaimodel = lineeditopenaimodel->text();

	globalpreferences.namesprompt = texteditnamesprompt->toPlainText();
	globalpreferences.organismsprompt = texteditorganismsprompt->toPlainText();
	globalpreferences.biologicalfunctionprompt = texteditbiologicalfunctionprompt->toPlainText();

	globalpreferences.rawdataprocessingmethod = comboboxrawdataprocessingmethod->currentIndex();
}


void cPreferencesTabDataProcessing::resetPreferences(cGlobalPreferences& globalpreferences) {
	comboboxlinebafprocessingmethod->setCurrentIndex(globalpreferences.linebafprocessingmethod);
	comboboxprofilebafprocessingmethod->setCurrentIndex(globalpreferences.profilebafprocessingmethod);

	lineeditpubchemsparqlendpoint->setText(globalpreferences.pubchemsparqlendpoint);

	lineeditopenrouterapiendpoint->setText(globalpreferences.openrouterapiendpoint);
	lineeditopenrouterkey->setText(globalpreferences.openrouterkey);
	lineeditopenroutermodel->setText(globalpreferences.openroutermodel);

	lineeditgroqapiendpoint->setText(globalpreferences.groqapiendpoint);
	lineeditgroqkey->setText(globalpreferences.groqkey);
	lineeditgroqmodel->setText(globalpreferences.groqmodel);

	lineeditgoogleapiendpoint->setText(globalpreferences.googleapiendpoint);
	lineeditgooglekey->setText(globalpreferences.googlekey);
	lineeditgooglemodel->setText(globalpreferences.googlemodel);

	lineeditopenaiapiendpoint->setText(globalpreferences.openaiapiendpoint);
	lineeditopenaikey->setText(globalpreferences.openaikey);
	lineeditopenaimodel->setText(globalpreferences.openaimodel);

	texteditnamesprompt->setText(globalpreferences.namesprompt);
	texteditorganismsprompt->setText(globalpreferences.organismsprompt);
	texteditbiologicalfunctionprompt->setText(globalpreferences.biologicalfunctionprompt);

	comboboxrawdataprocessingmethod->setCurrentIndex(globalpreferences.rawdataprocessingmethod);
}


cPreferencesTabDataProcessing::~cPreferencesTabDataProcessing() {
	delete labellinebafprocessingmethod;
	delete comboboxlinebafprocessingmethod;

	delete labelprofilebafprocessingmethod;
	delete comboboxprofilebafprocessingmethod;

	delete labelpubchemsparqlendpoint;
	delete lineeditpubchemsparqlendpoint;

	delete labelopenrouterapiendpoint;
	delete lineeditopenrouterapiendpoint;

	delete labelopenrouterkey;
	delete lineeditopenrouterkey;

	delete labelopenroutermodel;
	delete lineeditopenroutermodel;

	delete labelgroqapiendpoint;
	delete lineeditgroqapiendpoint;

	delete labelgroqkey;
	delete lineeditgroqkey;

	delete labelgroqmodel;
	delete lineeditgroqmodel;

	delete labelgoogleapiendpoint;
	delete lineeditgoogleapiendpoint;

	delete labelgooglekey;
	delete lineeditgooglekey;

	delete labelgooglemodel;
	delete lineeditgooglemodel;

	delete labelopenaiapiendpoint;
	delete lineeditopenaiapiendpoint;

	delete labelopenaikey;
	delete lineeditopenaikey;

	delete labelopenaimodel;
	delete lineeditopenaimodel;

	delete labelnamesprompt;
	delete texteditnamesprompt;

	delete labelorganismsprompt;
	delete texteditorganismsprompt;

	delete labelbiologicalfunctionprompt;
	delete texteditbiologicalfunctionprompt;

	delete labelrawdataprocessingmethod;
	delete comboboxrawdataprocessingmethod;

	delete defaultbutton;
	delete hlayout;
	delete hwidget;

	delete gridlayout;
	delete gridlayoutwidget;

	delete mainlayout;
}


void cPreferencesTabDataProcessing::defaultButtonReleased() {
	cGlobalPreferences gp;

	comboboxlinebafprocessingmethod->setCurrentIndex(gp.linebafprocessingmethod);
	comboboxprofilebafprocessingmethod->setCurrentIndex(gp.profilebafprocessingmethod);

	lineeditpubchemsparqlendpoint->setText(gp.pubchemsparqlendpoint);

	lineeditopenrouterapiendpoint->setText(gp.openrouterapiendpoint);
	lineeditopenrouterkey->setText(gp.openrouterkey);
	lineeditopenroutermodel->setText(gp.openroutermodel);

	lineeditgroqapiendpoint->setText(gp.groqapiendpoint);
	lineeditgroqkey->setText(gp.groqkey);
	lineeditgroqmodel->setText(gp.groqmodel);

	lineeditgoogleapiendpoint->setText(gp.googleapiendpoint);
	lineeditgooglekey->setText(gp.googlekey);
	lineeditgooglemodel->setText(gp.googlemodel);

	lineeditopenaiapiendpoint->setText(gp.openaiapiendpoint);
	lineeditopenaikey->setText(gp.openaikey);
	lineeditopenaimodel->setText(gp.openaimodel);

	texteditnamesprompt->setText(gp.namesprompt);
	texteditorganismsprompt->setText(gp.organismsprompt);
	texteditbiologicalfunctionprompt->setText(gp.biologicalfunctionprompt);

	comboboxrawdataprocessingmethod->setCurrentIndex(gp.rawdataprocessingmethod);
}

