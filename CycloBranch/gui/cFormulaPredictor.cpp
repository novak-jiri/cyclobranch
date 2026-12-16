#include "gui/cFormulaPredictor.h"

#include <xercesc/framework/MemBufInputSource.hpp>

#include <QTextBrowser>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QFormLayout>
#include <QScrollBar>
#include <QCheckBox>
#include <QPushButton>
#include <QSplitter>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QSpinBox>
#include <QKeyEvent>
#include <QAction>
#include <QLabel>
#include <QList>
#include <QLineEdit>
#include <QFileDialog>
#include <QMessageBox>
#include <QProgressDialog>
#include <QClipboard>
#include <QApplication>
#include <QInputDialog>

#include "core/cParameters.h"


cFormulaPredictor::cFormulaPredictor(cGlobalPreferences* globalpreferences, QWidget *parent) {
	this->parent = parent;
	this->globalpreferences = globalpreferences;

	formulapredictorthread = 0;
	chargevalue = 0;
	maximumcombinedelements = 0;
	basicformulacheck = false;
	advancedformulacheck = false;
	noratiocheck = false;
	mzvalue = 0;
	mzerror = 0;

	selectedions.clear();
	selectedelements.clear();
	ionitems.clear();

	success = false;
	terminatecomputation = false;
	errmsg = "";

	pchemresults.clear();
	wikiresults.clear();
	airesults.clear();

	setWindowTitle("Calculate Molecular Formula");
	setWindowIcon(QIcon(":/images/icons/formula.png"));

	menuBar = new QMenuBar(this);
	menuBar->setNativeMenuBar(false);
	menuFile = new QMenu(tr("&File"), this);
	menuSearch = new QMenu(tr("&Search"), this);
	menuHelp = new QMenu(tr("&Help"), this);

	toolbarFile = addToolBar(tr("File"));

	actionExportTable = new QAction(QIcon(":/images/icons/csv.png"), tr("&Export Table to CSV"), this);
	actionExportTable->setShortcut(QKeySequence(Qt::CTRL + Qt::Key_E));
	actionExportTable->setToolTip("Export Table to CSV (Ctrl + E)");
	toolbarFile->addAction(actionExportTable);
	connect(actionExportTable, SIGNAL(triggered()), this, SLOT(exportTableToCSV()));

	actionCloseWindow = new QAction(QIcon(":/images/icons/33.png"), tr("&Close"), this);
	actionCloseWindow->setShortcut(QKeySequence(Qt::Key_Escape));
	actionCloseWindow->setToolTip("Close (Esc)");
	toolbarFile->addAction(actionCloseWindow);
	connect(actionCloseWindow, SIGNAL(triggered()), this, SLOT(closeWindow()));

	toolbarSearch = addToolBar(tr("Search"));

	actionSearchPubChem = new QAction(QIcon(":/images/icons/searchp.png"), tr("Search &PubChem..."), this);
	actionSearchPubChem->setShortcut(QKeySequence(Qt::CTRL + Qt::Key_P));
	actionSearchPubChem->setToolTip("Search PubChem... (Ctrl + P)");
	toolbarSearch->addAction(actionSearchPubChem);
	connect(actionSearchPubChem, SIGNAL(triggered()), this, SLOT(searchPubChem()));

	actionSearchWikidata = new QAction(QIcon(":/images/icons/searchw.png"), tr("Search &Wikidata..."), this);
	actionSearchWikidata->setShortcut(QKeySequence(Qt::CTRL + Qt::Key_W));
	actionSearchWikidata->setToolTip("Search Wikidata... (Ctrl + W)");
	toolbarSearch->addAction(actionSearchWikidata);
	connect(actionSearchWikidata, SIGNAL(triggered()), this, SLOT(searchWikidata()));

	actionSearchAI = new QAction(QIcon(":/images/icons/searchai.png"), tr("Search using &AI..."), this);
	actionSearchAI->setShortcut(QKeySequence(Qt::CTRL + Qt::Key_A));
	actionSearchAI->setToolTip("Search using AI... (Ctrl + A)");
	toolbarSearch->addAction(actionSearchAI);
	connect(actionSearchAI, SIGNAL(triggered()), this, SLOT(searchAI()));

	toolbarHelp = addToolBar(tr("Help"));

	actionHTMLDocumentation = new QAction(QIcon(":/images/icons/3.png"), tr("&HTML Documentation"), this);
	actionHTMLDocumentation->setShortcut(QKeySequence(Qt::Key_F1));
	actionHTMLDocumentation->setToolTip("Show HTML Documentation (F1)");
	toolbarHelp->addAction(actionHTMLDocumentation);
	connect(actionHTMLDocumentation, SIGNAL(triggered()), this, SLOT(showHTMLDocumentation()));

	const int formwidth = 350;

	formlayout = new QFormLayout();

	doublespinboxmz = new QDoubleSpinBox();
	doublespinboxmz->setToolTip("Enter the value of m/z.");
	doublespinboxmz->setFixedWidth(formwidth);
	doublespinboxmz->setDecimals(6);
	doublespinboxmz->setRange(0, 1000000);
	doublespinboxmz->setSingleStep(1);
	doublespinboxmz->setValue(500.0);
	formlayout->addRow(tr("m/z: "), doublespinboxmz);

	spinboxcharge = new QSpinBox();
	spinboxcharge->setToolTip("Enter the value of charge. Use negative values in negative ion mode (e.g., -1).");
	spinboxcharge->setFixedWidth(formwidth);
	spinboxcharge->setRange(-100, 100);
	spinboxcharge->setSingleStep(1);
	spinboxcharge->setValue(1);
	formlayout->addRow(tr("Charge: "), spinboxcharge);

	doublespinboxmzerror = new QDoubleSpinBox();
	doublespinboxmzerror->setToolTip("Enter the m/z error tolerance in ppm.");
	doublespinboxmzerror->setFixedWidth(formwidth);
	doublespinboxmzerror->setDecimals(6);
	doublespinboxmzerror->setRange(0, 10000);
	doublespinboxmzerror->setSingleStep(1);
	doublespinboxmzerror->setValue(5.0);
	doublespinboxmzerror->setSuffix(" ppm");
	formlayout->addRow(tr("m/z Error Tolerance: "), doublespinboxmzerror);

	widgetiontypes = new cFragmentIonsListWidget(this);
	widgetiontypes->setToolTip("Select the types of ions to be generated.");
	widgetiontypes->setFixedWidth(formwidth);
	formlayout->addRow(tr("Ion Types: "), widgetiontypes);

	widgetelements = new cNeutralLossesListWidget(false, true, this);
	widgetelements->setToolTip("Define and select the chemical elements. Use the colon to limit the maximum number of occurrences of an element (e.g., S:2).");
	widgetelements->setFixedWidth(formwidth);
	formlayout->addRow(tr("Chemical Elements: "), widgetelements);

	spinboxmaximumcombinedelements = new QSpinBox();
	spinboxmaximumcombinedelements->setToolTip("Enter the maximum number of chemical elements in a neutral molecule (i.e., M).");
	spinboxmaximumcombinedelements->setRange(1, 10000);
	spinboxmaximumcombinedelements->setSingleStep(1);
	spinboxmaximumcombinedelements->setFixedWidth(formwidth);
	spinboxmaximumcombinedelements->setValue(200);
	formlayout->addRow(tr("Maximum Number of Combined Elements "), spinboxmaximumcombinedelements);

	checkboxbasicformula = new QCheckBox();
	checkboxbasicformula->setToolTip("Apply Senior's filtering rules.");
	checkboxbasicformula->setFixedWidth(formwidth);
	checkboxbasicformula->setChecked(true);
	formlayout->addRow(tr("Basic Formula Check: "), checkboxbasicformula);

	checkboxadvancedformula = new QCheckBox();
	checkboxadvancedformula->setToolTip("Apply advanced filtering rules.");
	checkboxadvancedformula->setFixedWidth(formwidth);
	checkboxadvancedformula->setChecked(true);
	formlayout->addRow(tr("Advanced Formula Check: "), checkboxadvancedformula);

	checkboxnoratio = new QCheckBox();
	checkboxnoratio->setToolTip("Check if the number of nitrogen atoms is less or equal to the number of oxygen atoms.");
	checkboxnoratio->setFixedWidth(formwidth);
	checkboxnoratio->setChecked(true);
	formlayout->addRow(tr("N/O Ratio Check: "), checkboxnoratio);

	predictbutton = new QPushButton("Calculate");
	predictbutton->setFixedWidth(100);
	//formlayout->addRow("", predictbutton);
	formlayout->addRow(predictbutton);
	connect(predictbutton, SIGNAL(released()), this, SLOT(predictButtonReleased()));

	cancelbutton = new QPushButton("Cancel");
	cancelbutton->setFixedWidth(100);
	//formlayout->addRow("", cancelbutton);
	formlayout->addRow(cancelbutton);
	connect(cancelbutton, SIGNAL(released()), this, SLOT(cancelButtonReleased()));

	formwidget = new QWidget();
	formwidget->setLayout(formlayout);

	peakstable = new QTableView(this);
	peakstablemodel = new QStandardItemModel(0, 0, this);
	proxymodel = new cSpectrumDetailProxyModel(this);
	proxymodel->setSourceModel(peakstablemodel);
	proxymodel->setDynamicSortFilter(false);
	peakstable->setModel(proxymodel);
	peakstable->setSortingEnabled(true);

	hsplitter = new QSplitter();
	hsplitter->setOrientation(Qt::Horizontal);

	vsplitter1 = new QSplitter();
	vsplitter1->setOrientation(Qt::Vertical);

	vsplitter2 = new QSplitter();
	vsplitter2->setOrientation(Qt::Vertical);

	vsplitter1->addWidget(peakstable);
	vsplitter2->addWidget(formwidget);

	QList<int> sizes;
	sizes.push_back(1900);
	sizes.push_back(100);

	hsplitter->addWidget(vsplitter1);
	hsplitter->addWidget(vsplitter2);

	hsplitter->setSizes(sizes);

	setCentralWidget(hsplitter);
	centralWidget()->setContentsMargins(5, 5, 5, 5);

	menuFile->addAction(actionExportTable);
	menuFile->addSeparator();
	menuFile->addAction(actionCloseWindow);

	menuSearch->addAction(actionSearchPubChem);
	menuSearch->addAction(actionSearchWikidata);
	menuSearch->addAction(actionSearchAI);

	menuHelp->addAction(actionHTMLDocumentation);

	menuBar->addMenu(menuFile);
	menuBar->addMenu(menuSearch);
	menuBar->addMenu(menuHelp);

	setMenuBar(menuBar);

	connect(widgetiontypes, SIGNAL(resetReleased()), this, SLOT(resetIonTypes()));

	resize(defaultwinsizex, defaultwinsizey);

	pubchemsearchwidget = new cPubChemSearchWidget();
	pubchemsearchwidget->hide();

	wikidatasearchwidget = new cWikidataSearchWidget();
	wikidatasearchwidget->hide();

	lastkeywordswikidata.clear();
	lastwikioption = 0;

	lastkeywordspubchem.clear();
	lastpubchemoption = 0;

	aisettings = new cAISettingsDialog(globalpreferences);
	aisettings->hide();

	aisearchwidget = new cAISearchWidget();
	aisearchwidget->hide();

	applyGlobalPreferences();
}


cFormulaPredictor::~cFormulaPredictor() {
	delete pubchemsearchwidget;
	delete wikidatasearchwidget;

	delete aisettings;
	delete aisearchwidget;

	delete doublespinboxmz;
	delete spinboxcharge;
	delete doublespinboxmzerror;
	delete widgetiontypes;
	delete widgetelements;
	delete spinboxmaximumcombinedelements;
	delete checkboxbasicformula;
	delete checkboxadvancedformula;
	delete checkboxnoratio;
	delete predictbutton;
	delete cancelbutton;

	delete formlayout;
	delete formwidget;

	deleteTable();

	delete peakstablemodel;
	delete proxymodel;
	delete peakstable;

	delete vsplitter1;
	delete vsplitter2;
		
	delete hsplitter;

	delete actionExportTable;
	delete actionCloseWindow;
	delete actionSearchPubChem;
	delete actionSearchWikidata;
	delete actionSearchAI;
	delete actionHTMLDocumentation;

	delete menuFile;
	delete menuSearch;
	delete menuHelp;

	delete menuBar;
}


void cFormulaPredictor::closeEvent(QCloseEvent *event) {
	hide();
	event->accept();
}


void cFormulaPredictor::applyGlobalPreferences() {
	if (globalpreferences) {
		resetIonTypes();
	}

	aisettings->applyGlobalPreferences();
}


void cFormulaPredictor::keyPressEvent(QKeyEvent *event) {
	if ((event->key() == Qt::Key_Enter) || (event->key() == Qt::Key_Return)) {
		predictButtonReleased();
    }

	if ((event->modifiers() == Qt::ControlModifier) && (event->key() == Qt::Key_C)) {
		QModelIndexList selectedindexes = peakstable->selectionModel()->selectedIndexes();
		QStandardItem* item;

		QString selectedtext;
		string itemtext;

		int selectedcount = selectedindexes.count();
		for (int i = 0; i < selectedcount; i++) {
			if (i > 0) {
				if (proxymodel->mapToSource(selectedindexes[i - 1]).row() != proxymodel->mapToSource(selectedindexes[i]).row()) {
					selectedtext += "\n";
				}
				else {
					selectedtext += "\t";
				}
			}

			item = peakstablemodel->itemFromIndex(proxymodel->mapToSource(selectedindexes[i]));
			if (item) {
				itemtext = item->text().toStdString();
				selectedtext += stripHTML(itemtext).c_str();
			}
		}
		selectedtext += "\n";
		QApplication::clipboard()->setText(selectedtext);
	}

	event->accept();
}


void cFormulaPredictor::preparePeaksTable() {
	deleteTable();

	pchemresults.clear();
	wikiresults.clear();
	airesults.clear();

	peakstable->setEditTriggers(QAbstractItemView::NoEditTriggers);
	peakstable->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
	peakstable->horizontalHeader()->setSectionsMovable(true);
	//peakstable->verticalHeader()->setDefaultSectionSize(30);

	peakstablemodel->setColumnCount(8); /* 9 */

	for (int i = 0; i < peakstablemodel->columnCount(); i++) {
		peakstablemodel->setHorizontalHeaderItem(i, new QStandardItem());
	}

	int currentcolumn = 0;

	peakstablemodel->horizontalHeaderItem(currentcolumn)->setText("Compound");
	currentcolumn++;

	peakstablemodel->horizontalHeaderItem(currentcolumn)->setText("Theoretical m/z");
	currentcolumn++;

	peakstablemodel->horizontalHeaderItem(currentcolumn)->setText("Error [ppm]");
	currentcolumn++;

	peakstablemodel->horizontalHeaderItem(currentcolumn)->setText("Selected Ion");
	currentcolumn++;

	peakstablemodel->horizontalHeaderItem(currentcolumn)->setText("Charge");
	currentcolumn++;

	peakstablemodel->horizontalHeaderItem(currentcolumn)->setText("PubChem Items");
	currentcolumn++;

	peakstablemodel->horizontalHeaderItem(currentcolumn)->setText("Wikidata Items");
	currentcolumn++;

	//peakstablemodel->horizontalHeaderItem(currentcolumn)->setText("AI Items");
	//currentcolumn++;

	peakstablemodel->horizontalHeaderItem(currentcolumn)->setText("Reference");
	peakstable->setItemDelegateForColumn(currentcolumn, new cViewButtonDelegate());

	int formulascount = (int)ionitems.size();
	peakstablemodel->setRowCount(formulascount);

	peakstable->setModel(0);
	proxymodel->setSourceModel(0);
	peakstable->setSortingEnabled(false);

	string link;
	for (int i = 0; i < formulascount; i++) {
		currentcolumn = 0;

		peakstablemodel->setItem(i, currentcolumn, new QStandardItem());
		peakstablemodel->item(i, currentcolumn)->setText(ionitems[i].ionformula.c_str());
		currentcolumn++;

		peakstablemodel->setItem(i, currentcolumn, new QStandardItem());
		peakstablemodel->item(i, currentcolumn)->setData(QVariant::fromValue(cropPrecisionToSixDecimalsByteArray(ionitems[i].theoreticalmz)), Qt::DisplayRole);
		currentcolumn++;

		peakstablemodel->setItem(i, currentcolumn, new QStandardItem());
		peakstablemodel->item(i, currentcolumn)->setData(QVariant::fromValue(cropPrecisionToSixDecimalsByteArray(ppmError(mzvalue, ionitems[i].theoreticalmz))), Qt::DisplayRole);
		currentcolumn++;

		peakstablemodel->setItem(i, currentcolumn, new QStandardItem());
		peakstablemodel->item(i, currentcolumn)->setText(ionitems[i].iontype.c_str());
		currentcolumn++;

		peakstablemodel->setItem(i, currentcolumn, new QStandardItem());
		peakstablemodel->item(i, currentcolumn)->setData(QVariant::fromValue(ionitems[i].charge), Qt::DisplayRole);
		currentcolumn++;

		peakstablemodel->setItem(i, currentcolumn, new QStandardItem());
		currentcolumn++;

		peakstablemodel->setItem(i, currentcolumn, new QStandardItem());
		currentcolumn++;

		//peakstablemodel->setItem(i, currentcolumn, new QStandardItem());
		//currentcolumn++;

		link = "https://pubchem.ncbi.nlm.nih.gov/#query=" + ionitems[i].ionformula;
		peakstablemodel->setItem(i, currentcolumn, new QStandardItem());
		peakstablemodel->item(i, currentcolumn)->setText(link.c_str());
	}

	proxymodel->setSourceModel(peakstablemodel);
	peakstable->setModel(proxymodel);
	peakstable->setSortingEnabled(true);

	for (int i = 0; i < peakstablemodel->columnCount(); i++) {
		peakstable->resizeColumnToContents(i);
	}

	//peakstable->setColumnWidth(4, min(1200, peakstable->columnWidth(4)));
}


void cFormulaPredictor::deleteTable() {
	for (int i = 0; i < peakstablemodel->columnCount(); i++) {
		if (peakstable->itemDelegateForColumn(i)) {
			delete peakstable->itemDelegateForColumn(i);
		}
	}
	peakstablemodel->clear();
}


void cFormulaPredictor::predictButtonReleased() {
	if (!globalpreferences) {
		return;
	}

	chargevalue = spinboxcharge->value();
	maximumcombinedelements = spinboxmaximumcombinedelements->value();

	basicformulacheck = checkboxbasicformula->isChecked();
	advancedformulacheck = checkboxadvancedformula->isChecked();
	noratiocheck = checkboxnoratio->isChecked();

	mzvalue = doublespinboxmz->value();
	mzerror = doublespinboxmzerror->value();

	selectedions.clear();
	selectedelements.clear();
	ionitems.clear();

	QMessageBox msgbox;
	errmsg = "";

	if (chargevalue == 0) {
		errmsg = "The charge cannot be zero !";
		msgbox.setText(errmsg.c_str());
		msgbox.exec();
		return;
	}

	for (int i = 0; i < widgetiontypes->getList()->count(); i++) {
		if (widgetiontypes->getList()->item(i)->isSelected()) {
			if ((globalpreferences->customions[i].positive && (chargevalue > 0)) || (!globalpreferences->customions[i].positive && (chargevalue < 0))) {
				selectedions.push_back(globalpreferences->customions[i]);
			}
		}
	}

	if (selectedions.empty()) {
		errmsg = "Please, select at least one valid ion type.\n\nIf charge > 0, select positive ions only.\nIf charge < 0, select negative ions only.";
		msgbox.setText(errmsg.c_str());
		msgbox.exec();
		return;
	}

	for (int i = 0; i < widgetelements->getList()->count(); i++) {
		if (widgetelements->getList()->item(i)->isSelected()) {
			selectedelements.push_back(widgetelements->getList()->item(i)->text().toStdString());
		}
	}

	if (selectedelements.empty()) {
		errmsg = "Please, select some chemical elements first.";
		msgbox.setText(errmsg.c_str());
		msgbox.exec();
		return;
	}

	predictbutton->setDisabled(true);
	predictbutton->setText("Calculating...");

	success = false;
	terminatecomputation = false;

	//cout << "Starting thread..." << endl;

	formulapredictorthread = new cFormulaPredictorThread();
	formulapredictorthread->initialize(chargevalue, maximumcombinedelements, basicformulacheck, advancedformulacheck, noratiocheck, mzvalue, mzerror, selectedions, selectedelements, ionitems, success, terminatecomputation, errmsg);
	connect(formulapredictorthread, SIGNAL(finished()), this, SLOT(formulaPredictorThreadFinished()));
	formulapredictorthread->start();
}


void cFormulaPredictor::cancelButtonReleased() {
	terminatecomputation = true;
}


void cFormulaPredictor::exportTableToCSV() {
	QString currentdir = "./";
	if (globalpreferences) {
		currentdir = globalpreferences->exportcsvdefaultdir;
	}

	QString filename = QFileDialog::getSaveFileName(this, tr("Export Table to CSV..."), currentdir, "Files (*.csv)");
	
	if (!filename.isEmpty()) {

		QProgressDialog progress("Exporting the CSV file...", "Cancel", 0, proxymodel->rowCount(), this);
		progress.setMinimumWidth(250);
		cEventFilter filter;
		progress.installEventFilter(&filter);
		progress.setMinimumDuration(0);
		progress.setWindowModality(Qt::ApplicationModal);
		progress.setValue(0);
		
		bool removefile = false;
		QFile file(filename);
		if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
			return;
		}

		QTextStream out(&file);

		for (int i = 0; i < peakstablemodel->columnCount(); i++) {
			out << "\"" << peakstablemodel->horizontalHeaderItem(i)->text() << "\"";
			if (i < peakstablemodel->columnCount() - 1) {
				out << ",";
			}
		}
		out << endl;

		QStandardItem* item;
		string str;
		for (int i = 0; i < proxymodel->rowCount(); i++) {

			for (int j = 0; j < peakstablemodel->columnCount(); j++) {
				item = peakstablemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, j)));
				if (item) {
					str = item->data(Qt::DisplayRole).toString().toStdString();
					out << "\"" << stripHTML(str).c_str() << "\"";
					if (j < peakstablemodel->columnCount() - 1) {
						out << ",";
					}
				}
				else {
					if (j < peakstablemodel->columnCount() - 1) {
						out << ",";
					}
				}
			}
			out << endl;

			progress.setValue(i);
			if (progress.wasCanceled()) {
				removefile = true;
				break;
			}
		}

		file.close();

		if (removefile) {
			file.remove();
		}

		progress.setValue(proxymodel->rowCount());

	}
}


void cFormulaPredictor::showHTMLDocumentation() {
	#if OS_TYPE == WIN
		QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo("docs/html/calculatemolecularformula.html").absoluteFilePath()));
	#else
		QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(installdir + "docs/html/calculatemolecularformula.html").absoluteFilePath()));
	#endif
}


void cFormulaPredictor::closeWindow() {
	hide();
}


void cFormulaPredictor::resetIonTypes() {
	if (globalpreferences) {
		widgetiontypes->getList()->clear();
		for (int i = 0; i < (int)globalpreferences->customions.size(); i++) {
			widgetiontypes->getList()->addItem(globalpreferences->customions[i].name.c_str());
			if (globalpreferences->customions[i].name.compare("[M+H]+") == 0) {
				widgetiontypes->getList()->item(i)->setSelected(true);
			}
		}
	}
}


void cFormulaPredictor::formulaPredictorThreadFinished() {
	QMessageBox msgbox;
	
	if (success) {
		preparePeaksTable();
	}
	else {
		msgbox.setText(errmsg.c_str());
		msgbox.exec();
	}

	predictbutton->setText("Calculate");
	predictbutton->setDisabled(false);
}


void cFormulaPredictor::searchPubChem() {
	bool repeatsearch = false;
	if (pchemresults.size() > 0) {
		QMessageBox::StandardButton reply;
		reply = QMessageBox::question(this, "Search PubChem...", "Search again ?", QMessageBox::Yes | QMessageBox::No);

		if (reply == QMessageBox::Yes) {
			repeatsearch = true;
		}
	}

	if (repeatsearch || (pchemresults.size() == 0)) {

		const QStringList items {
			tr("Names (online)"),
			tr("Names (online, old version)"),
			tr("Taxa (online)"),
			tr("References (online)"),
			tr("Keywords in Reference Titles (online)"),
			tr("Names (custom SPARQL endpoint)"),
			tr("Taxa (custom SPARQL endpoint)"),
			tr("References (custom SPARQL endpoint)"),
			tr("Keywords in Reference Titles (custom SPARQL endpoint)") 
		};

		bool ok;
		QString item = QInputDialog::getItem(this, tr("Search PubChem..."), tr("Search for:"), items, lastpubchemoption, false, &ok);
		if (ok && !item.isEmpty()) {

			if (item.toStdString().compare(items[0].toStdString()) == 0) {
				lastpubchemoption = 0;
				searchPubChemNamesOnlineForFormula();
			}

			if (item.toStdString().compare(items[1].toStdString()) == 0) {
				lastpubchemoption = 1;
				searchPubChemNamesOnlineRESTForFormula();
			}

			if (item.toStdString().compare(items[2].toStdString()) == 0) {
				lastpubchemoption = 2;
				searchPubChemTaxonsOnlineForFormula();
			}

			if (item.toStdString().compare(items[3].toStdString()) == 0) {
				lastpubchemoption = 3;
				searchPubChemReferencesOnlineForFormula(false);
			}

			if (item.toStdString().compare(items[4].toStdString()) == 0) {
				lastpubchemoption = 4;
				searchPubChemReferencesOnlineForFormula(true);
			}

			if (item.toStdString().compare(items[5].toStdString()) == 0) {
				lastpubchemoption = 5;
				searchPubChemNamesOfflineForFormula();
			}

			if (item.toStdString().compare(items[6].toStdString()) == 0) {
				lastpubchemoption = 6;
				searchPubChemTaxonsOfflineForFormula();
			}

			if (item.toStdString().compare(items[7].toStdString()) == 0) {
				lastpubchemoption = 7;
				searchPubChemReferencesOfflineForFormula(false);
			}

			if (item.toStdString().compare(items[8].toStdString()) == 0) {
				lastpubchemoption = 8;
				searchPubChemReferencesOfflineForFormula(true);
			}

		}

	}

	pubchemsearchwidget->show();
	pubchemsearchwidget->activateWindow();
	if (pubchemsearchwidget->isMinimized()) {
		pubchemsearchwidget->showNormal();
	}
}


void cFormulaPredictor::searchPubChemNamesOnlineForFormula() {
	ostringstream outhtml;
	bool errormsg = false;

	int formulacol = 0;
	int mzcol = 1;
	int pchemcol = 5;

	set<string> formulas;
	QStandardItem* itemname;
	QStandardItem* itemmz;
	QStandardItem* pchemres;

	multimap<double, string> invertedmultimap;

	pchemresults.clear();

	string tmpstr;

	multimap<string, string> formulatocid;

	for (int i = 0; i < proxymodel->rowCount(); i++) {
		itemname = peakstablemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, formulacol)));
		if (itemname) {
			formulas.insert(itemname->text().toStdString());

			itemmz = peakstablemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, mzcol)));
			if (itemmz) {
				invertedmultimap.insert(make_pair(itemmz->data(Qt::DisplayRole).toDouble(), itemname->text().toStdString()));
			}
		}
	}

	if (formulas.size() == 0) {
		return;
	}

	const int limit = 1000;

	if (formulas.size() > limit) {
		QMessageBox msgBox;
		QString errstr = "The maximum number of formulas to be searched is " + QVariant(limit).toString() + ". You generated " + QVariant((int)formulas.size()).toString() + " formulas. ";
		errstr += "Please, optimize the search settings.";
		msgBox.setText(errstr);
		msgBox.exec();
		return;
	}

	int maxthreadsbackup = QThreadPool::globalInstance()->maxThreadCount();
	int maxparallelqueries = 1;

	QThreadPool::globalInstance()->setMaxThreadCount(maxparallelqueries);

	vector<string> formulastringvector;
	string formulastring;
	int formulacnt = 0;

	for (auto& it : formulas) {
		if (!formulastring.empty()) {
			formulastring += ",";
		}
		formulastring += "%22";
		formulastring += removeOnesFromFormula(it, "");
		formulastring += "%22";
		formulacnt++;
		if (formulacnt % 50 == 0) {
			formulastringvector.push_back(formulastring);
			formulastring.clear();
		}
	}

	if (!formulastring.empty()) {
		formulastringvector.push_back(formulastring);
		formulastring.clear();
	}

	//for (auto& it : formulastringvector) {
	//	cout << it << endl;
	//}

	QProgressDialog firstdialog("Searching compound identifiers...", "Cancel", 0, (int)formulastringvector.size(), this);
	firstdialog.setMinimumWidth(250);
	cEventFilter firstfilter;
	firstdialog.installEventFilter(&firstfilter);
	firstdialog.setMinimumDuration(0);
	firstdialog.setWindowModality(Qt::ApplicationModal);
	firstdialog.setValue(0);

	QFutureWatcher<string> firstfuturewatcher;
	QObject::connect(&firstfuturewatcher, SIGNAL(finished()), &firstdialog, SLOT(reset()));
	QObject::connect(&firstdialog, SIGNAL(canceled()), &firstfuturewatcher, SLOT(cancel()));
	QObject::connect(&firstfuturewatcher, SIGNAL(progressRangeChanged(int, int)), &firstdialog, SLOT(setRange(int, int)));
	QObject::connect(&firstfuturewatcher, SIGNAL(progressValueChanged(int)), &firstdialog, SLOT(setValue(int)));

	QFuture<string> firstfuture = QtConcurrent::mapped(formulastringvector.begin(), formulastringvector.end(), cPubChemRDFRESTCIDReader());

	firstfuturewatcher.setFuture(firstfuture);

	firstdialog.exec();

	if (firstfuturewatcher.isCanceled()) {
		QThreadPool::globalInstance()->clear();
	}

	firstfuturewatcher.waitForFinished();

	if (!firstfuturewatcher.isCanceled()) {

		cPubChemRDFRESTCIDReader pubchemformulareader;
		multimap<string, string> reducedcids;

		string firstfutureresult;
		size_t tmpformulapos;
		string tmpformulacid;

		for (int i = 0; i < (int)formulastringvector.size(); i++) {
			reducedcids.clear();
			firstfutureresult = firstfuture.resultAt(i);

			if (firstfutureresult.substr(0, 5).compare("Error") == 0) {
				outhtml << "<div>" << firstfutureresult << "</div>" << endl;
				errormsg = true;

				firstfutureresult.clear();
				break;
			}

			pubchemformulareader.getReducedCIDs(firstfutureresult, reducedcids);

			for (const auto& it : reducedcids) {
				//cout << it.first << " " << it.second << endl;

				tmpformulapos = it.second.rfind('/');
				if (tmpformulapos != string::npos) {
					tmpformulacid = it.second.substr(tmpformulapos + 1);
					formulatocid.insert(make_pair(addOnesToFormula(it.first), tmpformulacid));
				}
			}
		}

		string compoundstring;

		int compoundcnt = 0;
		vector<string> compoundstringvector;

		for (const auto& it : formulatocid) {
			if (!compoundstring.empty()) {
				compoundstring += ",";
			}
			compoundstring += "compound:";
			compoundstring += it.second;
			compoundcnt++;
			if (compoundcnt % 100 == 0) {
				compoundstringvector.push_back(compoundstring);
				compoundstring.clear();
			}
		}

		if (!compoundstring.empty()) {
			compoundstringvector.push_back(compoundstring);
			compoundstring.clear();
		}

		//for (auto& it : compoundstringvector) {
		//	cout << it << endl;
		//}

		QProgressDialog seconddialog("Searching names...", "Cancel", 0, (int)compoundstringvector.size(), this);
		seconddialog.setMinimumWidth(250);
		cEventFilter secondfilter;
		seconddialog.installEventFilter(&secondfilter);
		seconddialog.setMinimumDuration(0);
		seconddialog.setWindowModality(Qt::ApplicationModal);
		seconddialog.setValue(0);

		QFutureWatcher<string> secondfuturewatcher;
		QObject::connect(&secondfuturewatcher, SIGNAL(finished()), &seconddialog, SLOT(reset()));
		QObject::connect(&seconddialog, SIGNAL(canceled()), &secondfuturewatcher, SLOT(cancel()));
		QObject::connect(&secondfuturewatcher, SIGNAL(progressRangeChanged(int, int)), &seconddialog, SLOT(setRange(int, int)));
		QObject::connect(&secondfuturewatcher, SIGNAL(progressValueChanged(int)), &seconddialog, SLOT(setValue(int)));

		QFuture<string> secondfuture = QtConcurrent::mapped(compoundstringvector.begin(), compoundstringvector.end(), cPubChemRDFRESTNameReader());

		secondfuturewatcher.setFuture(secondfuture);

		seconddialog.exec();

		if (secondfuturewatcher.isCanceled()) {
			QThreadPool::globalInstance()->clear();
		}

		secondfuturewatcher.waitForFinished();

		if (!secondfuturewatcher.isCanceled()) {

			cPubChemRDFRESTNameReader pubchemnamereader;
			multimap<string, string> reducednames;

			map<string, multimap<string, string> > namesmap;
			string secondfutureresult;

			//bool servererror = false;
			string tmpcid1;
			string tmpcid2;
			size_t tmpcidpos;

			for (int i = 0; i < (int)compoundstringvector.size(); i++) {
				reducednames.clear();
				secondfutureresult = secondfuture.resultAt(i);

				if (secondfutureresult.substr(0, 5).compare("Error") == 0) {
					outhtml << "<div>" << secondfutureresult << "</div>" << endl;
					errormsg = true;

					secondfutureresult.clear();
					break;
				}

				pubchemnamereader.getReducedNames(secondfutureresult, reducednames);

				for (const auto& it : formulatocid) {
					for (const auto& it2 : reducednames) {
						//cout << it.first << " " << it.second << " " << it2.first << " " << it2.second << endl;

						tmpcid1 = it.second;
						tmpcid2.clear();
						tmpcidpos = it2.first.rfind('/');
						if (tmpcidpos != string::npos) {
							tmpcid2 = it2.first.substr(tmpcidpos + 1);
						}
						if (tmpcid1.compare(tmpcid2) == 0) {
							namesmap[it.first].insert(make_pair(it2.first, it2.second));
						}
					}
				}
			}

			if (!errormsg) {
				outhtml << "<div>The search process has been completed successfully !</div>";
			}
			else {
				QThreadPool::globalInstance()->setMaxThreadCount(maxthreadsbackup);
				pubchemsearchwidget->setHTML(outhtml.str());
				return;
			}

			outhtml << "<div><br/>---<br/></div>";

			for (auto& it : namesmap) {
				pchemresults[it.first] = (int)it.second.size();
			}

			string link;

			for (auto& it : invertedmultimap) {
				tmpstr = it.second.substr(0, it.second.find(","));

				if (namesmap.count(tmpstr) > 0) {
					link = "https://pubchem.ncbi.nlm.nih.gov/#query=" + tmpstr;

					outhtml << "<div>";
					outhtml << std::fixed << std::setprecision(6);
					outhtml << "m/z " << it.first << ", " << it.second << ", <a href=\"" << link << "\">" << link << "</a>";
					outhtml << "<br/>";

					if (pchemresults[tmpstr] == 1) {
						outhtml << pchemresults[tmpstr] << " name found:";
					}
					else {
						outhtml << pchemresults[tmpstr] << " names found:";
					}
					outhtml << "<br/>";

					size_t tmpidpos;
					string tmpid;

					for (auto& it2 : namesmap[tmpstr]) {
						tmpidpos = it2.first.rfind('/');
						tmpid.clear();
						if (tmpidpos != string::npos) {
							tmpid = it2.first.substr(tmpidpos + 1);
						}

						outhtml << "<a href=\"" << it2.first << "\">" << tmpid << "</a>; " << it2.second << "<br/>";
					}
					outhtml << "</div>";
				}
			}

		}

	}

	QThreadPool::globalInstance()->setMaxThreadCount(maxthreadsbackup);

	for (int i = 0; i < proxymodel->rowCount(); i++) {
		itemname = peakstablemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, formulacol)));
		pchemres = peakstablemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, pchemcol)));

		if (itemname && pchemres) {
			if (pchemresults.count(itemname->text().toStdString()) == 1) {
				pchemres->setData(QVariant::fromValue(pchemresults[itemname->text().toStdString()]), Qt::DisplayRole);
			}
			else {
				pchemres->setData("", Qt::DisplayRole);
			}
		}
	}

	pubchemsearchwidget->setHTML(outhtml.str());
}


void cFormulaPredictor::searchPubChemNamesOnlineRESTForFormula() {
	ostringstream outhtml;

	int formulacol = 0;
	int mzcol = 1;
	int pchemcol = 5;

	set<string> formulas;
	QStandardItem* itemname;
	QStandardItem* itemmz;
	QStandardItem* pchemres;

	multimap<double, string> invertedmultimap;
	set<string> errorset;

	pchemresults.clear();
	vector<string> cidsvector;

	string tmpstr;

	bool allempty = true;

	for (int i = 0; i < proxymodel->rowCount(); i++) {
		itemname = peakstablemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, formulacol)));
		if (itemname) {
			formulas.insert(itemname->text().toStdString());

			itemmz = peakstablemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, mzcol)));
			if (itemmz) {
				invertedmultimap.insert(make_pair(itemmz->data(Qt::DisplayRole).toDouble(), itemname->text().toStdString()));
			}
		}
	}

	if (formulas.size() == 0) {
		return;
	}

	const int limit = 1000;

	if (formulas.size() > limit) {
		QMessageBox msgBox;
		QString errstr = "The maximum number of formulas to be searched is " + QVariant(limit).toString() + ". You generated " + QVariant((int)formulas.size()).toString() + " formulas. ";
		errstr += "Please, optimize the search settings.";
		msgBox.setText(errstr);
		msgBox.exec();
		return;
	}

	int maxthreadsbackup = QThreadPool::globalInstance()->maxThreadCount();
	int maxparallelqueries = 1;

	QThreadPool::globalInstance()->setMaxThreadCount(maxparallelqueries);

	vector<string> vformulas;
	for (auto& it : formulas) {
		vformulas.push_back(it);
	}

	QProgressDialog firstdialog("Searching compounds (CIDs)...", "Cancel", 0, (int)formulas.size(), this);
	firstdialog.setMinimumWidth(250);
	cEventFilter firstfilter;
	firstdialog.installEventFilter(&firstfilter);
	firstdialog.setMinimumDuration(0);
	firstdialog.setWindowModality(Qt::ApplicationModal);
	firstdialog.setValue(0);

	QFutureWatcher<string> firstfuturewatcher;
	QObject::connect(&firstfuturewatcher, SIGNAL(finished()), &firstdialog, SLOT(reset()));
	QObject::connect(&firstdialog, SIGNAL(canceled()), &firstfuturewatcher, SLOT(cancel()));
	QObject::connect(&firstfuturewatcher, SIGNAL(progressRangeChanged(int, int)), &firstdialog, SLOT(setRange(int, int)));
	QObject::connect(&firstfuturewatcher, SIGNAL(progressValueChanged(int)), &firstdialog, SLOT(setValue(int)));

	QFuture<string> firstfuture = QtConcurrent::mapped(vformulas.begin(), vformulas.end(), cPubChemPUGRESTCIDReader());

	firstfuturewatcher.setFuture(firstfuture);

	firstdialog.exec();

	if (firstfuturewatcher.isCanceled()) {
		QThreadPool::globalInstance()->clear();
	}

	firstfuturewatcher.waitForFinished();

	if (!firstfuturewatcher.isCanceled()) {

		cidsvector.resize(vformulas.size());

		cPubChemPUGRESTCIDReader pubchemformulareader;
		int count;
		string firstfutureresult;
		for (int i = 0; i < (int)vformulas.size(); i++) {
			firstfutureresult = firstfuture.resultAt(i);

			if (firstfutureresult.substr(0, 6).compare("@ERROR") == 0) {
				firstfutureresult.clear();
			}

			if (!firstfutureresult.empty()) {
				allempty = false;
			}

			count = pubchemformulareader.getNumberOfCIDs(firstfutureresult);
			if (count > 0) {
				pchemresults[vformulas[i]] = pubchemformulareader.getNumberOfCIDs(firstfutureresult);
				pubchemformulareader.getCommaSeparatedCIDs(firstfutureresult, cidsvector[i], false);
				//pubchemformulareader.attachVectorOfCIDs(firstfutureresult, allcids);
			}

			if (firstfutureresult.find("Status:") != string::npos) {
				if (firstfutureresult.find("Status: 404") == string::npos) {
					errorset.insert(vformulas[i]);
				}
			}
		}

		QProgressDialog seconddialog("Searching compounds (Names)...", "Cancel", 0, (int)cidsvector.size(), this);
		seconddialog.setMinimumWidth(250);
		cEventFilter secondfilter;
		seconddialog.installEventFilter(&secondfilter);
		seconddialog.setMinimumDuration(0);
		seconddialog.setWindowModality(Qt::ApplicationModal);
		seconddialog.setValue(0);

		QFutureWatcher<string> secondfuturewatcher;
		QObject::connect(&secondfuturewatcher, SIGNAL(finished()), &seconddialog, SLOT(reset()));
		QObject::connect(&seconddialog, SIGNAL(canceled()), &secondfuturewatcher, SLOT(cancel()));
		QObject::connect(&secondfuturewatcher, SIGNAL(progressRangeChanged(int, int)), &seconddialog, SLOT(setRange(int, int)));
		QObject::connect(&secondfuturewatcher, SIGNAL(progressValueChanged(int)), &seconddialog, SLOT(setValue(int)));

		QFuture<string> secondfuture = QtConcurrent::mapped(cidsvector.begin(), cidsvector.end(), cPubChemPUGRESTNameReader());

		secondfuturewatcher.setFuture(secondfuture);

		seconddialog.exec();

		if (secondfuturewatcher.isCanceled()) {
			QThreadPool::globalInstance()->clear();
		}

		secondfuturewatcher.waitForFinished();

		if (!secondfuturewatcher.isCanceled()) {

			cPubChemPUGRESTNameReader pubchemnamereader;
			set<string> reducednames;
			string link;

			map<string, set<string> > namesmap;
			string secondfutureresult;

			bool servererror = false;

			for (int i = 0; i < (int)vformulas.size(); i++) {
				if (cidsvector[i].empty()) {
					continue;
				}

				reducednames.clear();
				secondfutureresult = secondfuture.resultAt(i);

				if (secondfutureresult.substr(0, 6).compare("@ERROR") == 0) {
					secondfutureresult.clear();
				}

				pubchemnamereader.getReducedNames(secondfutureresult, reducednames);

				if (!reducednames.empty()) {
					namesmap[vformulas[i]] = reducednames;
				}

				if (secondfutureresult.find("Status:") != string::npos) {
					if (secondfutureresult.find("Status: 404") == string::npos) {
						set<string> tmperrset;
						string status;

						if (secondfutureresult.find("Status: 414") != string::npos) {
							tmperrset.insert("Too many names, this item must be checked manually.");
							namesmap[vformulas[i]] = tmperrset;
						}
						else {
							tmperrset.insert("No names found, try again or later.");
							namesmap[vformulas[i]] = tmperrset;

							servererror = true;

							status = vformulas[i];
							status += ", <a href=\"https://pubchem.ncbi.nlm.nih.gov/#query=" + vformulas[i] + "\">";
							status += "https://pubchem.ncbi.nlm.nih.gov/#query=" + vformulas[i];
							status += "</a>";

							errorset.insert(status);
						}
					}
				}
			}

			if (errorset.size() > 0) {
				outhtml << "<div>";
				outhtml << "The queries on the following formulas returned an error:<br/>";
				for (auto& it : errorset) {
					outhtml << it << "<br/>";
				}
				outhtml << "</div>";
			}

			if (servererror) {
				outhtml << "<div>Try to repeat the search process again or later !</div>";
			}
			else {
				if (allempty) {
					outhtml << "<div>Failed to connect to the server. Please, check your Internet connection, firewall or antivirus settings !</div>";
				}
				else {
					outhtml << "<div>The search process has been completed successfully !</div>";
				}
			}

			outhtml << "<div><br/>---<br/></div>";

			for (auto& it : invertedmultimap) {
				tmpstr = it.second;

				if (namesmap[tmpstr].size() > 0) {
					link = "https://pubchem.ncbi.nlm.nih.gov/#query=" + tmpstr;

					outhtml << "<div>";
					outhtml << std::fixed << std::setprecision(6);
					outhtml << "m/z " << it.first << ", " << it.second << ", <a href=\"" << link << "\">" << link << "</a> (";
					outhtml << pchemresults[tmpstr];
					outhtml << " compound";
					if (pchemresults[tmpstr] > 1) {
						outhtml << "s found";
					}
					outhtml << ")<br/>";

					outhtml << "Names: " << "<br/>";
					for (auto& it2 : namesmap[tmpstr]) {
						outhtml << it2 << "<br/>";
					}
					outhtml << "</div>";
				}
			}

		}

	}

	QThreadPool::globalInstance()->setMaxThreadCount(maxthreadsbackup);

	for (int i = 0; i < proxymodel->rowCount(); i++) {
		itemname = peakstablemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, formulacol)));
		pchemres = peakstablemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, pchemcol)));

		if (itemname && pchemres) {
			if (pchemresults.count(itemname->text().toStdString()) == 1) {
				pchemres->setData(QVariant::fromValue(pchemresults[itemname->text().toStdString()]), Qt::DisplayRole);
			}
			else {
				pchemres->setData("", Qt::DisplayRole);
			}
		}
	}

	pubchemsearchwidget->setHTML(outhtml.str());
}


void cFormulaPredictor::searchPubChemNamesOfflineForFormula() {
	ostringstream outhtml;
	bool errormsg = false;

	int formulacol = 0;
	int mzcol = 1;
	int pchemcol = 5;

	set<string> formulas;
	QStandardItem* itemname;
	QStandardItem* itemmz;
	QStandardItem* pchemres;

	multimap<double, string> invertedmultimap;

	pchemresults.clear();

	string tmpstr;

	for (int i = 0; i < proxymodel->rowCount(); i++) {
		itemname = peakstablemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, formulacol)));
		if (itemname) {
			formulas.insert(itemname->text().toStdString());

			itemmz = peakstablemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, mzcol)));
			if (itemmz) {
				invertedmultimap.insert(make_pair(itemmz->data(Qt::DisplayRole).toDouble(), itemname->text().toStdString()));
			}
		}
	}

	if (formulas.size() == 0) {
		return;
	}

	const int limit = 5000;

	if (formulas.size() > limit) {
		QMessageBox msgBox;
		QString errstr = "The maximum number of formulas to be searched is " + QVariant(limit).toString() + ". You generated " + QVariant((int)formulas.size()).toString() + " formulas. ";
		errstr += "Please, optimize the search settings.";
		msgBox.setText(errstr);
		msgBox.exec();
		return;
	}

	vector<string> xformulas;
	for (auto& it : formulas) {
		xformulas.push_back(it);
	}

	vector<string> wformula;
	vector<string> wcompound;
	vector<string> wcompoundlabel;
	string emptystring;
	size_t wsize = 0;

	vector<string> queries;
	string query;

	string queryheader;
	string queryfooter;

	bool usepost = true;

	//PREFIX skos: <http://www.w3.org/2004/02/skos/core#>	
	//PREFIX sio: <http://semanticscience.org/resource/>

	//SELECT DISTINCT ?formula ?compound ?compoundLabel
	//WHERE {
	//  VALUES ?formula { "x" }
	//  ?compound skos:prefLabel ?compoundLabel .
	//  ?compound sio:SIO_000008 ?descriptor_formula .
	//  ?descriptor_formula sio:SIO_000300 ?formula .
	//}
	//ORDER BY ?formula

	queryheader = globalpreferences->pubchemsparqlendpoint.toStdString();
	queryheader += "?query=PREFIX%20skos%3A%20%3Chttp%3A%2F%2Fwww.w3.org%2F2004%2F02%2Fskos%2Fcore%23%3E%09%0APREFIX%20sio%3A%20%3Chttp%3A%2F%2Fsemanticscience.org%2Fresource%2F%3E%0A%0ASELECT%20DISTINCT%20%3Fformula%20%3Fcompound%20%3FcompoundLabel%0AWHERE%20%7B%0AVALUES%20%3Fformula%20%7B";
	queryfooter = "%20%7D%0A%3Fcompound%20skos%3AprefLabel%20%3FcompoundLabel%20.%0A%3Fcompound%20sio%3ASIO_000008%20%3Fdescriptor_formula%20.%0A%3Fdescriptor_formula%20sio%3ASIO_000300%20%3Fformula%20.%0A%7D%0AORDER%20BY%20%3Fformula";

	query = queryheader;
	for (size_t i = 0; i < xformulas.size(); i++) {
		if (usepost) {
			if ((i > 0) && (i % 100 == 0)) {
				query += queryfooter;
				queries.push_back(query);
				query = queryheader;
			}
		}
		else {
			if ((i > 0) && (i % 10 == 0)) {
				query += queryfooter;
				queries.push_back(query);
				query = queryheader;
			}
		}

		query += "%20%22";
		query += removeOnesFromFormula(xformulas[i], "");
		query += "%22";
	}

	query += queryfooter;
	queries.push_back(query);

	vector<string> xmlresults;
	string xmlresult;

	QProgressDialog* progress;
	cEventFilter filter;

	progress = new QProgressDialog("Searching...", "Cancel", 0, (int)queries.size(), this);
	progress->setMinimumWidth(250);
	progress->installEventFilter(&filter);
	progress->setMinimumDuration(0);
	progress->setWindowModality(Qt::ApplicationModal);
	progress->setValue(0);

	for (size_t i = 0; i < queries.size(); i++) {
		progress->setValue((int)i);

		QNetworkAccessManager networkmanager;
		QNetworkRequest request;
		QNetworkReply* response;

		if (usepost) {
			QString body = queries[i].substr(queries[i].find('?') + 1).c_str();
			request.setHeader(QNetworkRequest::ContentTypeHeader, "application/x-www-form-urlencoded");
			request.setUrl(QUrl(globalpreferences->pubchemsparqlendpoint.toStdString().c_str()));
			response = networkmanager.post(request, body.toUtf8());
		}
		else {
			request.setUrl(QUrl(queries[i].c_str()));
			response = networkmanager.get(request);
		}

		QEventLoop loop;

		QTimer timer;
		timer.setSingleShot(true);
		timer.start(10000);

		// restart timer, if the response is slow
		QObject::connect(response, &QNetworkReply::readyRead, [&]() {
			timer.start(10000);
			});

		// abort timer
		QObject::connect(&timer, &QTimer::timeout, [&]() {
			if (response->isRunning()) {
				response->abort();
			}
			loop.quit();
			});

		QObject::connect(response, SIGNAL(finished()), &loop, SLOT(quit()));
		loop.exec();

		if (!timer.isActive()) {
			QMessageBox msgBox;
			QString errstr = "Network Error: The server is not responding.\n\nIs the PubChem SPARQL Endpoint configured properly in Preferences->Data Processing (\"";
			errstr += globalpreferences->pubchemsparqlendpoint;
			errstr += "\") ?";
			msgBox.setText(errstr);
			msgBox.exec();

			progress->cancel();
		}
		else {
			timer.stop();

			if (response->error() != QNetworkReply::NoError) {
				QMessageBox msgBox;
				QString errstr = "Network Error: ";
				errstr += response->errorString();
				errstr += ".\n\nIs the PubChem SPARQL Endpoint configured properly in Preferences->Data Processing (\"";
				errstr += globalpreferences->pubchemsparqlendpoint;
				errstr += "\") ?";
				msgBox.setText(errstr);
				msgBox.exec();

				progress->cancel();
			}
		}

		xmlresult = response->readAll().toStdString();
		//cout << xmlresult << endl;

		xmlresults.push_back(xmlresult);

		response->deleteLater();

		if (progress->wasCanceled()) {
			break;
		}
	}

	if (progress->wasCanceled()) {
		pubchemsearchwidget->setHTML("");

		delete progress;

		return;
	}

	for (size_t i = 0; i < xmlresults.size(); i++) {

		XercesDOMParser* parser = new XercesDOMParser();

		MemBufInputSource* membuf = new MemBufInputSource((const XMLByte*)xmlresults[i].c_str(), xmlresults[i].length(), "bufid", false);
		parser->parse(*membuf);

		DOMDocument* document = parser->getDocument();

		DOMElement* root = document->getDocumentElement();

		if (!root) {
			return;
		}

		if (compareElementTagName(root, "sparql")) {

			DOMNode* currentNode1 = root->getFirstChild();
			while (currentNode1) {


				if (currentNode1->getNodeType() == DOMNode::ELEMENT_NODE) {

					DOMElement* currentElement1 = dynamic_cast<xercesc::DOMElement*>(currentNode1);
					if (compareElementTagName(currentElement1, "results")) {

						// childrens of results
						DOMNode* currentNode2 = currentNode1->getFirstChild();
						while (currentNode2) {


							if (currentNode2->getNodeType() == DOMNode::ELEMENT_NODE) {

								DOMElement* currentElement2 = dynamic_cast<xercesc::DOMElement*>(currentNode2);
								if (compareElementTagName(currentElement2, "result")) {

									wformula.push_back(emptystring);
									wcompound.push_back(emptystring);
									wcompoundlabel.push_back(emptystring);
									wsize++;

									// childrens of result
									DOMNode* currentNode3 = currentNode2->getFirstChild();
									while (currentNode3) {


										if (currentNode3->getNodeType() == DOMNode::ELEMENT_NODE) {

											DOMElement* currentElement3 = dynamic_cast<xercesc::DOMElement*>(currentNode3);
											if (compareElementTagName(currentElement3, "binding")) {

												string name = getAttribute(currentElement3, "name");

												if (name.compare("formula") == 0) {


													// childrens of binding
													DOMNode* currentNode4 = currentNode3->getFirstChild();
													while (currentNode4) {


														if (currentNode4->getNodeType() == DOMNode::ELEMENT_NODE) {

															DOMElement* currentElement4 = dynamic_cast<xercesc::DOMElement*>(currentNode4);
															if (compareElementTagName(currentElement4, "literal")) {

																char* temp = XMLString::transcode(currentElement4->getTextContent());
																string formula(temp);
																XMLString::release(&temp);

																wformula[wsize - 1] = formula;
																//cout << formula << " " << i << endl;

															}

														}


														currentNode4 = currentNode4->getNextSibling();

													}

												}

												if (name.compare("compoundLabel") == 0) {


													// childrens of binding
													DOMNode* currentNode4 = currentNode3->getFirstChild();
													while (currentNode4) {


														if (currentNode4->getNodeType() == DOMNode::ELEMENT_NODE) {

															DOMElement* currentElement4 = dynamic_cast<xercesc::DOMElement*>(currentNode4);
															if (compareElementTagName(currentElement4, "literal")) {

																char* temp = XMLString::transcode(currentElement4->getTextContent());
																string compoundlabel(temp);
																XMLString::release(&temp);

																wcompoundlabel[wsize - 1] = compoundlabel;
																//cout << compoundlabel << " " << i << endl;

															}

														}


														currentNode4 = currentNode4->getNextSibling();

													}


												}

												if (name.compare("compound") == 0) {


													// childrens of binding
													DOMNode* currentNode4 = currentNode3->getFirstChild();
													while (currentNode4) {


														if (currentNode4->getNodeType() == DOMNode::ELEMENT_NODE) {

															DOMElement* currentElement4 = dynamic_cast<xercesc::DOMElement*>(currentNode4);
															if (compareElementTagName(currentElement4, "uri")) {

																char* temp = XMLString::transcode(currentElement4->getTextContent());
																string compound(temp);
																XMLString::release(&temp);

																wcompound[wsize - 1] = compound;
																//cout << compound << " " << i << endl;

															}

														}


														currentNode4 = currentNode4->getNextSibling();

													}


												}

											}

										}


										currentNode3 = currentNode3->getNextSibling();

									}


								}

							}


							currentNode2 = currentNode2->getNextSibling();

						}


					}

				}


				currentNode1 = currentNode1->getNextSibling();

			}


		}

		delete membuf;
		delete parser;

	}

	progress->setValue((int)queries.size());

	if (progress->wasCanceled()) {
		pubchemsearchwidget->setHTML("");

		delete progress;

		return;
	}

	for (size_t i = 0; i < wformula.size(); i++) {
		wformula[i] = addOnesToFormula(wformula[i]);
	}

	map<string, int> reducedwformulamap;

	for (size_t i = 0; i < wformula.size(); i++) {
		if (reducedwformulamap.count(wformula[i]) == 0) {
			reducedwformulamap[wformula[i]] = 1;
		}
		else {
			reducedwformulamap[wformula[i]]++;
		}
	}

	for (auto& it : reducedwformulamap) {
		pchemresults[it.first] = it.second;
	}

	if (!errormsg) {
		outhtml << "<div>The search process has been completed successfully !</div>";
	}
	else {
		pubchemsearchwidget->setHTML(outhtml.str());
		delete progress;
		return;
	}

	outhtml << "<div><br/>---<br/></div>";

	map<string, multimap<string, string> > namesmap;

	for (size_t i = 0; i < wformula.size(); i++) {
		namesmap[wformula[i]].insert(std::pair<string, string>(wcompound[i], wcompoundlabel[i]));
	}

	string link;

	for (auto& it : invertedmultimap) {
		tmpstr = it.second.substr(0, it.second.find(","));

		if (namesmap.count(tmpstr) > 0) {
			link = "https://pubchem.ncbi.nlm.nih.gov/#query=" + tmpstr;

			outhtml << "<div>";
			outhtml << std::fixed << std::setprecision(6);
			outhtml << "m/z " << it.first << ", " << it.second << ", <a href=\"" << link << "\">" << link << "</a>";
			outhtml << "<br/>";

			if (pchemresults[tmpstr] == 1) {
				outhtml << pchemresults[tmpstr] << " name found:";
			}
			else {
				outhtml << pchemresults[tmpstr] << " names found:";
			}
			outhtml << "<br/>";

			size_t tmpidpos;
			string tmpid;

			for (auto& it2 : namesmap[tmpstr]) {
				tmpidpos = it2.first.rfind('/');
				tmpid.clear();
				if (tmpidpos != string::npos) {
					tmpid = it2.first.substr(tmpidpos + 1);
				}

				outhtml << "<a href=\"" << it2.first << "\">" << tmpid << "</a>; " << it2.second << "<br/>";
			}
			outhtml << "</div>";
		}
	}

	for (int i = 0; i < proxymodel->rowCount(); i++) {
		itemname = peakstablemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, formulacol)));
		pchemres = peakstablemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, pchemcol)));

		if (itemname && pchemres) {
			if (pchemresults.count(itemname->text().toStdString()) == 1) {
				pchemres->setData(QVariant::fromValue(pchemresults[itemname->text().toStdString()]), Qt::DisplayRole);
			}
			else {
				pchemres->setData("", Qt::DisplayRole);
			}
		}
	}

	pubchemsearchwidget->setHTML(outhtml.str());

	delete progress;
}


void cFormulaPredictor::searchPubChemTaxonsOnlineForFormula() {
	ostringstream outhtml;
	bool errormsg = false;

	int formulacol = 0;
	int mzcol = 1;
	int pchemcol = 5;

	set<string> formulas;
	QStandardItem* itemname;
	QStandardItem* itemmz;
	QStandardItem* pchemres;

	multimap<double, string> invertedmultimap;

	pchemresults.clear();

	string tmpstr;

	multimap<string, string> formulatocid;

	for (int i = 0; i < proxymodel->rowCount(); i++) {
		itemname = peakstablemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, formulacol)));
		if (itemname) {
			formulas.insert(itemname->text().toStdString());

			itemmz = peakstablemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, mzcol)));
			if (itemmz) {
				invertedmultimap.insert(make_pair(itemmz->data(Qt::DisplayRole).toDouble(), itemname->text().toStdString()));
			}
		}
	}

	if (formulas.size() == 0) {
		return;
	}

	const int limit = 1000;

	if (formulas.size() > limit) {
		QMessageBox msgBox;
		QString errstr = "The maximum number of formulas to be searched is " + QVariant(limit).toString() + ". You generated " + QVariant((int)formulas.size()).toString() + " formulas. ";
		errstr += "Please, optimize the search settings.";
		msgBox.setText(errstr);
		msgBox.exec();
		return;
	}

	//bool allempty = true;

	int maxthreadsbackup = QThreadPool::globalInstance()->maxThreadCount();
	int maxparallelqueries = 1;

	QThreadPool::globalInstance()->setMaxThreadCount(maxparallelqueries);

	vector<string> formulastringvector;
	string formulastring;
	int formulacnt = 0;

	for (auto& it : formulas) {
		if (!formulastring.empty()) {
			formulastring += ",";
		}
		formulastring += "%22";
		formulastring += removeOnesFromFormula(it, "");
		formulastring += "%22";
		formulacnt++;
		if (formulacnt % 50 == 0) {
			formulastringvector.push_back(formulastring);
			formulastring.clear();
		}
	}

	if (!formulastring.empty()) {
		formulastringvector.push_back(formulastring);
		formulastring.clear();
	}

	//for (auto& it : formulastringvector) {
	//	cout << it << endl;
	//}

	QProgressDialog firstdialog("Searching compound identifiers...", "Cancel", 0, (int)formulastringvector.size(), this);
	firstdialog.setMinimumWidth(250);
	cEventFilter firstfilter;
	firstdialog.installEventFilter(&firstfilter);
	firstdialog.setMinimumDuration(0);
	firstdialog.setWindowModality(Qt::ApplicationModal);
	firstdialog.setValue(0);

	QFutureWatcher<string> firstfuturewatcher;
	QObject::connect(&firstfuturewatcher, SIGNAL(finished()), &firstdialog, SLOT(reset()));
	QObject::connect(&firstdialog, SIGNAL(canceled()), &firstfuturewatcher, SLOT(cancel()));
	QObject::connect(&firstfuturewatcher, SIGNAL(progressRangeChanged(int, int)), &firstdialog, SLOT(setRange(int, int)));
	QObject::connect(&firstfuturewatcher, SIGNAL(progressValueChanged(int)), &firstdialog, SLOT(setValue(int)));

	QFuture<string> firstfuture = QtConcurrent::mapped(formulastringvector.begin(), formulastringvector.end(), cPubChemRDFRESTCIDReader());

	firstfuturewatcher.setFuture(firstfuture);

	firstdialog.exec();

	if (firstfuturewatcher.isCanceled()) {
		QThreadPool::globalInstance()->clear();
	}

	firstfuturewatcher.waitForFinished();

	if (!firstfuturewatcher.isCanceled()) {

		cPubChemRDFRESTCIDReader pubchemformulareader;
		multimap<string, string> reducedcids;

		string firstfutureresult;
		size_t tmpformulapos;
		string tmpformulacid;

		for (int i = 0; i < (int)formulastringvector.size(); i++) {
			reducedcids.clear();
			firstfutureresult = firstfuture.resultAt(i);

			if (firstfutureresult.substr(0, 5).compare("Error") == 0) {
				outhtml << "<div>" << firstfutureresult << "</div>" << endl;
				errormsg = true;

				firstfutureresult.clear();
				break;
			}

			pubchemformulareader.getReducedCIDs(firstfutureresult, reducedcids);

			for (const auto& it : reducedcids) {
				//cout << it.first << " " << it.second << endl;

				tmpformulapos = it.second.rfind('/');
				if (tmpformulapos != string::npos) {
					tmpformulacid = it.second.substr(tmpformulapos + 1);
					formulatocid.insert(make_pair(addOnesToFormula(it.first), tmpformulacid));
				}
			}
		}

		string compoundstring;

		int compoundcnt = 0;
		vector<string> compoundstringvector;

		for (const auto& it : formulatocid) {
			if (!compoundstring.empty()) {
				compoundstring += ",";
			}
			compoundstring += "compound:";
			compoundstring += it.second;
			compoundcnt++;
			if (compoundcnt % 100 == 0) {
				compoundstringvector.push_back(compoundstring);
				compoundstring.clear();
			}
		}

		if (!compoundstring.empty()) {
			compoundstringvector.push_back(compoundstring);
			compoundstring.clear();
		}

		//for (auto& it : compoundstringvector) {
		//	cout << it << endl;
		//}

		QProgressDialog seconddialog("Searching taxa...", "Cancel", 0, (int)compoundstringvector.size(), this);
		seconddialog.setMinimumWidth(250);
		cEventFilter secondfilter;
		seconddialog.installEventFilter(&secondfilter);
		seconddialog.setMinimumDuration(0);
		seconddialog.setWindowModality(Qt::ApplicationModal);
		seconddialog.setValue(0);

		QFutureWatcher<string> secondfuturewatcher;
		QObject::connect(&secondfuturewatcher, SIGNAL(finished()), &seconddialog, SLOT(reset()));
		QObject::connect(&seconddialog, SIGNAL(canceled()), &secondfuturewatcher, SLOT(cancel()));
		QObject::connect(&secondfuturewatcher, SIGNAL(progressRangeChanged(int, int)), &seconddialog, SLOT(setRange(int, int)));
		QObject::connect(&secondfuturewatcher, SIGNAL(progressValueChanged(int)), &seconddialog, SLOT(setValue(int)));

		QFuture<string> secondfuture = QtConcurrent::mapped(compoundstringvector.begin(), compoundstringvector.end(), cPubChemRDFRESTTaxonReader());

		secondfuturewatcher.setFuture(secondfuture);

		seconddialog.exec();

		if (secondfuturewatcher.isCanceled()) {
			QThreadPool::globalInstance()->clear();
		}

		secondfuturewatcher.waitForFinished();

		if (!secondfuturewatcher.isCanceled()) {

			cPubChemRDFRESTTaxonReader pubchemtaxonreader;
			multimap<string, string> reducedtaxons;

			map<string, multimap<string, string> > taxonsmap;
			string secondfutureresult;

			//bool servererror = false;
			string tmpcid1;
			string tmpcid2;
			size_t tmpcidpos;

			for (int i = 0; i < (int)compoundstringvector.size(); i++) {
				reducedtaxons.clear();
				secondfutureresult = secondfuture.resultAt(i);

				if (secondfutureresult.substr(0, 5).compare("Error") == 0) {
					outhtml << "<div>" << secondfutureresult << "</div>" << endl;
					errormsg = true;

					secondfutureresult.clear();
					break;
				}

				pubchemtaxonreader.getReducedTaxons(secondfutureresult, reducedtaxons);

				for (const auto& it : formulatocid) {
					for (const auto& it2 : reducedtaxons) {
						//cout << it.first << " " << it.second << " " << it2.first << " " << it2.second << endl;

						tmpcid1 = it.second;
						tmpcid2.clear();
						tmpcidpos = it2.first.rfind('/');
						if (tmpcidpos != string::npos) {
							tmpcid2 = it2.first.substr(tmpcidpos + 1);
						}
						if (tmpcid1.compare(tmpcid2) == 0) {
							taxonsmap[it.first].insert(make_pair(it2.first, it2.second));
						}
					}
				}
			}

			set<string> compoundset;
			set<string> taxonset;

			for (auto& it : taxonsmap) {
				for (auto& it2 : it.second) {
					compoundset.insert(it2.first);
					taxonset.insert(it2.second);
				}
			}

			size_t tmppos;

			compoundstring.clear();
			compoundstringvector.clear();
			compoundcnt = 0;

			for (auto& it : compoundset) {
				if (!compoundstring.empty()) {
					compoundstring += ",";
				}
				tmppos = it.rfind('/');
				if (tmppos != string::npos) {
					compoundstring += "compound:";
					compoundstring += it.substr(tmppos + 1);
					compoundcnt++;
				}
				if (compoundcnt % 100 == 0) {
					compoundstringvector.push_back(compoundstring);
					compoundstring.clear();
				}
			}

			if (!compoundstring.empty()) {
				compoundstringvector.push_back(compoundstring);
				compoundstring.clear();
			}

			string taxonstring;

			int taxoncnt = 0;
			vector<string> taxonstringvector;

			for (auto& it : taxonset) {
				if (!taxonstring.empty()) {
					taxonstring += ",";
				}
				tmppos = it.rfind('/');
				if (tmppos != string::npos) {
					taxonstring += "taxonomy:";
					taxonstring += it.substr(tmppos + 1);
					taxoncnt++;
				}
				if (taxoncnt % 100 == 0) {
					taxonstringvector.push_back(taxonstring);
					taxonstring.clear();
				}
			}

			if (!taxonstring.empty()) {
				taxonstringvector.push_back(taxonstring);
				taxonstring.clear();
			}

			map<string, string> compoundlabelmap;
			map<string, string> taxonlabelmap;

			QProgressDialog thirddialog("Searching compound names...", "Cancel", 0, (int)compoundstringvector.size(), this);
			thirddialog.setMinimumWidth(250);
			cEventFilter thirdfilter;
			thirddialog.installEventFilter(&thirdfilter);
			thirddialog.setMinimumDuration(0);
			thirddialog.setWindowModality(Qt::ApplicationModal);
			thirddialog.setValue(0);

			QFutureWatcher<string> thirdfuturewatcher;
			QObject::connect(&thirdfuturewatcher, SIGNAL(finished()), &thirddialog, SLOT(reset()));
			QObject::connect(&thirddialog, SIGNAL(canceled()), &thirdfuturewatcher, SLOT(cancel()));
			QObject::connect(&thirdfuturewatcher, SIGNAL(progressRangeChanged(int, int)), &thirddialog, SLOT(setRange(int, int)));
			QObject::connect(&thirdfuturewatcher, SIGNAL(progressValueChanged(int)), &thirddialog, SLOT(setValue(int)));

			QFuture<string> thirdfuture = QtConcurrent::mapped(compoundstringvector.begin(), compoundstringvector.end(), cPubChemRDFRESTNameReader());

			thirdfuturewatcher.setFuture(thirdfuture);

			thirddialog.exec();

			if (thirdfuturewatcher.isCanceled()) {
				QThreadPool::globalInstance()->clear();
			}

			thirdfuturewatcher.waitForFinished();

			if (!thirdfuturewatcher.isCanceled()) {

				cPubChemRDFRESTNameReader pubchemnamereader;
				multimap<string, string> reducedcompoundnames;

				string thirdfutureresult;

				for (int i = 0; i < compoundstringvector.size(); i++) {
					reducedcompoundnames.clear();
					thirdfutureresult = thirdfuture.resultAt(i);

					if (thirdfutureresult.substr(0, 5).compare("Error") == 0) {
						outhtml << "<div>" << thirdfutureresult << "</div>" << endl;
						errormsg = true;

						thirdfutureresult.clear();
						break;
					}

					pubchemnamereader.getReducedNames(thirdfutureresult, reducedcompoundnames);

					compoundlabelmap.insert(reducedcompoundnames.begin(), reducedcompoundnames.end());
				}

				QProgressDialog fourthdialog("Searching taxon names...", "Cancel", 0, (int)taxonstringvector.size(), this);
				fourthdialog.setMinimumWidth(250);
				cEventFilter fourthfilter;
				fourthdialog.installEventFilter(&fourthfilter);
				fourthdialog.setMinimumDuration(0);
				fourthdialog.setWindowModality(Qt::ApplicationModal);
				fourthdialog.setValue(0);

				QFutureWatcher<string> fourthfuturewatcher;
				QObject::connect(&fourthfuturewatcher, SIGNAL(finished()), &fourthdialog, SLOT(reset()));
				QObject::connect(&fourthdialog, SIGNAL(canceled()), &fourthfuturewatcher, SLOT(cancel()));
				QObject::connect(&fourthfuturewatcher, SIGNAL(progressRangeChanged(int, int)), &fourthdialog, SLOT(setRange(int, int)));
				QObject::connect(&fourthfuturewatcher, SIGNAL(progressValueChanged(int)), &fourthdialog, SLOT(setValue(int)));

				QFuture<string> fourthfuture = QtConcurrent::mapped(taxonstringvector.begin(), taxonstringvector.end(), cPubChemRDFRESTTaxonNameReader());

				fourthfuturewatcher.setFuture(fourthfuture);

				fourthdialog.exec();

				if (fourthfuturewatcher.isCanceled()) {
					QThreadPool::globalInstance()->clear();
				}

				fourthfuturewatcher.waitForFinished();

				if (!fourthfuturewatcher.isCanceled()) {

					cPubChemRDFRESTTaxonNameReader pubchemtaxonnamereader;
					multimap<string, string> reducedtaxonnames;

					string fourthfutureresult;

					for (int i = 0; i < taxonstringvector.size(); i++) {
						reducedtaxonnames.clear();
						fourthfutureresult = fourthfuture.resultAt(i);

						if (fourthfutureresult.substr(0, 5).compare("Error") == 0) {
							outhtml << "<div>" << fourthfutureresult << "</div>" << endl;
							errormsg = true;

							fourthfutureresult.clear();
							break;
						}

						pubchemtaxonnamereader.getReducedTaxons(fourthfutureresult, reducedtaxonnames);

						taxonlabelmap.insert(reducedtaxonnames.begin(), reducedtaxonnames.end());
					}

					if (!errormsg) {
						outhtml << "<div>The search process has been completed successfully !</div>";
					}
					else {
						QThreadPool::globalInstance()->setMaxThreadCount(maxthreadsbackup);
						pubchemsearchwidget->setHTML(outhtml.str());
						return;
					}

					outhtml << "<div><br/>---<br/></div>";

					map<string, set<string> > reducedwformulamap;

					for (auto& it : taxonsmap) {
						for (auto& it2 : it.second) {
							reducedwformulamap[it.first].insert(it2.second);
						}
					}

					for (auto& it : reducedwformulamap) {
						pchemresults[it.first] = (int)it.second.size();
					}

					for (auto& it : formulatocid) {
						if (pchemresults.count(it.first) == 0) {
							pchemresults[it.first] = 0;
						}
					}

					string link;

					for (auto& it : invertedmultimap) {
						tmpstr = it.second.substr(0, it.second.find(","));

						if (taxonsmap[tmpstr].size() > 0) {
							link = "https://pubchem.ncbi.nlm.nih.gov/#query=" + tmpstr;

							outhtml << "<div>";
							outhtml << std::fixed << std::setprecision(6);
							outhtml << "m/z " << it.first << ", " << it.second << ", <a href=\"" << link << "\">" << link << "</a>";
							outhtml << "<br/>";

							set<string> ctmp;
							set<string> ttmp;

							for (auto& it2 : taxonsmap[tmpstr]) {
								ctmp.insert(it2.first);
								ttmp.insert(it2.second);
							}

							if ((ctmp.size() > 0) && ((ttmp.size() > 0))) {
								outhtml << ttmp.size();
								if (ttmp.size() > 1) {
									outhtml << " taxa were associated with ";
								}
								else {
									outhtml << " taxon was associated with ";
								}
								outhtml << ctmp.size();
								if (ctmp.size() > 1) {
									outhtml << " compounds";
								}
								else {
									outhtml << " compound";
								}

								outhtml << "<br/>";
							}

							size_t tmpidpos;
							string tmpidtaxon;
							string tmpidlabel;

							for (auto& it2 : taxonsmap[tmpstr]) {
								tmpidpos = it2.second.rfind('/');
								tmpidtaxon.clear();
								if (tmpidpos != string::npos) {
									tmpidtaxon = it2.second.substr(tmpidpos + 1);
								}

								tmpidpos = it2.first.rfind('/');
								tmpidlabel.clear();
								if (tmpidpos != string::npos) {
									tmpidlabel = it2.first.substr(tmpidpos + 1);
								}
								outhtml << "<a href=\"" << it2.second << "\">" << tmpidtaxon << "</a>, <a href=\"" << it2.first << "\">" << tmpidlabel << "</a>; ";
								outhtml << taxonlabelmap[it2.second] << ", " << compoundlabelmap[it2.first] << "<br/>";
							}
							outhtml << "</div>";
						}
					}

				}

			}

		}

	}

	QThreadPool::globalInstance()->setMaxThreadCount(maxthreadsbackup);

	for (int i = 0; i < proxymodel->rowCount(); i++) {
		itemname = peakstablemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, formulacol)));
		pchemres = peakstablemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, pchemcol)));

		if (itemname && pchemres) {
			if (pchemresults.count(itemname->text().toStdString()) == 1) {
				pchemres->setData(QVariant::fromValue(pchemresults[itemname->text().toStdString()]), Qt::DisplayRole);
			}
			else {
				pchemres->setData("", Qt::DisplayRole);
			}
		}
	}

	pubchemsearchwidget->setHTML(outhtml.str());
}


void cFormulaPredictor::searchPubChemTaxonsOfflineForFormula() {
	ostringstream outhtml;
	bool errormsg = false;

	int formulacol = 0;
	int mzcol = 1;
	int pchemcol = 5;

	set<string> formulas;
	QStandardItem* itemname;
	QStandardItem* itemmz;
	QStandardItem* pchemres;

	multimap<double, string> invertedmultimap;

	pchemresults.clear();

	string tmpstr;

	for (int i = 0; i < proxymodel->rowCount(); i++) {
		itemname = peakstablemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, formulacol)));
		if (itemname) {
			formulas.insert(itemname->text().toStdString());

			itemmz = peakstablemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, mzcol)));
			if (itemmz) {
				invertedmultimap.insert(make_pair(itemmz->data(Qt::DisplayRole).toDouble(), itemname->text().toStdString()));
			}
		}
	}

	if (formulas.size() == 0) {
		return;
	}

	const int limit = 5000;

	if (formulas.size() > limit) {
		QMessageBox msgBox;
		QString errstr = "The maximum number of formulas to be searched is " + QVariant(limit).toString() + ". You generated " + QVariant((int)formulas.size()).toString() + " formulas. ";
		errstr += "Please, optimize the search settings.";
		msgBox.setText(errstr);
		msgBox.exec();
		return;
	}

	vector<string> xformulas;
	for (auto& it : formulas) {
		xformulas.push_back(it);
	}

	pchemresults.clear();

	vector<string> wformula;
	vector<string> wtaxon;
	vector<string> wtaxonlabel;
	vector<string> wcompound;
	vector<string> wcompoundlabel;
	string emptystring;
	size_t wsize = 0;

	vector<string> queries;
	string query;

	string queryheader;
	string queryfooter;

	bool usepost = true;

	//PREFIX obo: <http://purl.obolibrary.org/obo/>
	//PREFIX skos: <http://www.w3.org/2004/02/skos/core#>	
	//PREFIX sio: <http://semanticscience.org/resource/>

	//SELECT DISTINCT ?formula ?taxon ?taxonLabel
	//WHERE {
	//  VALUES ?formula { "x" }
	//  ?taxon skos:prefLabel ?taxonLabel .
	//  ?compound obo:RO_0002162 ?taxon .
	//  ?compound sio:SIO_000008 ?descriptor_formula .
	//  ?descriptor_formula sio:SIO_000300 ?formula .
	//}
	//ORDER BY ?formula

	//PREFIX obo: <http://purl.obolibrary.org/obo/>
	//PREFIX skos: <http://www.w3.org/2004/02/skos/core#>	
	//PREFIX sio: <http://semanticscience.org/resource/>

	//SELECT DISTINCT ?formula ?compound ?compoundLabel ?taxon ?taxonLabel
	//WHERE {
	//  VALUES ?formula { "x" }
	//  ?taxon skos:prefLabel ?taxonLabel .
	//  ?compound skos:prefLabel ?compoundLabel .
	//  ?compound obo:RO_0002162 ?taxon .
	//  ?compound sio:SIO_000008 ?descriptor_formula .
	//  ?descriptor_formula sio:SIO_000300 ?formula .
	//}
	//ORDER BY ?formula

	//PREFIX obo: <http://purl.obolibrary.org/obo/>
	//PREFIX skos: <http://www.w3.org/2004/02/skos/core#>	
	//PREFIX sio: <http://semanticscience.org/resource/>

	//SELECT DISTINCT ?formula ?compound ?compoundLabel ?taxon ?taxonLabel
	//WHERE {
	//  VALUES ?formula { "x" }
	//  ?descriptor_formula sio:SIO_000300 ?formula .
	//  ?compound sio:SIO_000008 ?descriptor_formula ; skos:prefLabel ?compoundLabel .
	//  OPTIONAL {
	// 	  ?compound obo:RO_0002162 ?taxon .
	//    ?taxon skos:prefLabel ?taxonLabel .
	//  }
	//}
	//ORDER BY ?formula

	queryheader = globalpreferences->pubchemsparqlendpoint.toStdString();

	//queryheader += "?query=PREFIX%20obo%3A%20%3Chttp%3A%2F%2Fpurl.obolibrary.org%2Fobo%2F%3E%0APREFIX%20skos%3A%20%3Chttp%3A%2F%2Fwww.w3.org%2F2004%2F02%2Fskos%2Fcore%23%3E%09%0APREFIX%20sio%3A%20%3Chttp%3A%2F%2Fsemanticscience.org%2Fresource%2F%3E%0A%0ASELECT%20DISTINCT%20%3Fformula%20%3Ftaxon%20%3FtaxonLabel%0AWHERE%20%7B%0A%20%20VALUES%20%3Fformula%20%7B";
	//queryfooter = "%20%7D%0A%20%20%3Ftaxon%20skos%3AprefLabel%20%3FtaxonLabel%20.%0A%20%20%3Fcompound%20obo%3ARO_0002162%20%3Ftaxon%20.%0A%20%20%3Fcompound%20sio%3ASIO_000008%20%3Fdescriptor_formula%20.%0A%20%20%3Fdescriptor_formula%20sio%3ASIO_000300%20%3Fformula%20.%0A%7D%0AORDER%20BY%20%3Fformula";

	//queryheader += "?query=PREFIX%20obo%3A%20%3Chttp%3A%2F%2Fpurl.obolibrary.org%2Fobo%2F%3E%0APREFIX%20skos%3A%20%3Chttp%3A%2F%2Fwww.w3.org%2F2004%2F02%2Fskos%2Fcore%23%3E%09%0APREFIX%20sio%3A%20%3Chttp%3A%2F%2Fsemanticscience.org%2Fresource%2F%3E%0ASELECT%20DISTINCT%20%3Fformula%20%3Fcompound%20%3FcompoundLabel%20%3Ftaxon%20%3FtaxonLabel%0AWHERE%20%7B%0A%20%20VALUES%20%3Fformula%20%7B";
	//queryfooter = "%20%7D%0A%20%20%3Ftaxon%20skos%3AprefLabel%20%3FtaxonLabel%20.%0A%20%20%3Fcompound%20skos%3AprefLabel%20%3FcompoundLabel%20.%0A%20%20%3Fcompound%20obo%3ARO_0002162%20%3Ftaxon%20.%0A%20%20%3Fcompound%20sio%3ASIO_000008%20%3Fdescriptor_formula%20.%0A%20%20%3Fdescriptor_formula%20sio%3ASIO_000300%20%3Fformula%20.%0A%7D%0AORDER%20BY%20%3Fformula";

	queryheader += "?query=%09PREFIX%20obo%3A%20%3Chttp%3A%2F%2Fpurl.obolibrary.org%2Fobo%2F%3E%0A%09PREFIX%20skos%3A%20%3Chttp%3A%2F%2Fwww.w3.org%2F2004%2F02%2Fskos%2Fcore%23%3E%09%0A%09PREFIX%20sio%3A%20%3Chttp%3A%2F%2Fsemanticscience.org%2Fresource%2F%3E%0A%0A%09SELECT%20DISTINCT%20%3Fformula%20%3Fcompound%20%3FcompoundLabel%20%3Ftaxon%20%3FtaxonLabel%0A%09WHERE%20%7B%0A%09%20%20VALUES%20%3Fformula%20%7B";
	queryfooter = "%20%7D%0A%20%20%20%20%20%20%3Fdescriptor_formula%20sio%3ASIO_000300%20%3Fformula%20.%0A%09%20%20%3Fcompound%20sio%3ASIO_000008%20%3Fdescriptor_formula%20%3B%20skos%3AprefLabel%20%3FcompoundLabel%20.%0A%20%20%20%20%20%20OPTIONAL%20%7B%0A%20%20%09%20%20%20%20%3Fcompound%20obo%3ARO_0002162%20%3Ftaxon%20.%0A%20%20%20%20%20%20%20%20%3Ftaxon%20skos%3AprefLabel%20%3FtaxonLabel%20.%0A%20%20%20%20%20%20%7D%0A%09%7D%0A%09ORDER%20BY%20%3Fformula";
	
	query = queryheader;
	for (size_t i = 0; i < xformulas.size(); i++) {
		if (usepost) {
			if ((i > 0) && (i % 100 == 0)) {
				query += queryfooter;
				queries.push_back(query);
				query = queryheader;
			}
		}
		else {
			if ((i > 0) && (i % 10 == 0)) {
				query += queryfooter;
				queries.push_back(query);
				query = queryheader;
			}
		}

		query += "%20%22";
		query += removeOnesFromFormula(xformulas[i], "");
		query += "%22";
	}

	query += queryfooter;
	queries.push_back(query);

	vector<string> xmlresults;
	string xmlresult;

	QProgressDialog* progress;
	cEventFilter filter;

	progress = new QProgressDialog("Searching...", "Cancel", 0, (int)queries.size(), this);
	progress->setMinimumWidth(250);
	progress->installEventFilter(&filter);
	progress->setMinimumDuration(0);
	progress->setWindowModality(Qt::ApplicationModal);
	progress->setValue(0);

	for (size_t i = 0; i < queries.size(); i++) {
		progress->setValue((int)i);

		QNetworkAccessManager networkmanager;
		QNetworkRequest request;
		QNetworkReply* response;

		if (usepost) {
			QString body = queries[i].substr(queries[i].find('?') + 1).c_str();
			request.setHeader(QNetworkRequest::ContentTypeHeader, "application/x-www-form-urlencoded");
			request.setUrl(QUrl(globalpreferences->pubchemsparqlendpoint.toStdString().c_str()));
			response = networkmanager.post(request, body.toUtf8());
		}
		else {
			request.setUrl(QUrl(queries[i].c_str()));
			response = networkmanager.get(request);
		}

		QEventLoop loop;

		QTimer timer;
		timer.setSingleShot(true);
		timer.start(10000);

		// restart timer, if the response is slow
		QObject::connect(response, &QNetworkReply::readyRead, [&]() {
			timer.start(10000);
			});

		// abort timer
		QObject::connect(&timer, &QTimer::timeout, [&]() {
			if (response->isRunning()) {
				response->abort();
			}
			loop.quit();
			});

		QObject::connect(response, SIGNAL(finished()), &loop, SLOT(quit()));
		loop.exec();

		if (!timer.isActive()) {
			QMessageBox msgBox;
			QString errstr = "Network Error: The server is not responding.\n\nIs the PubChem SPARQL Endpoint configured properly in Preferences->Data Processing (\"";
			errstr += globalpreferences->pubchemsparqlendpoint;
			errstr += "\") ?";
			msgBox.setText(errstr);
			msgBox.exec();

			progress->cancel();
		}
		else {
			timer.stop();

			if (response->error() != QNetworkReply::NoError) {
				QMessageBox msgBox;
				QString errstr = "Network Error: ";
				errstr += response->errorString();
				errstr += ".\n\nIs the PubChem SPARQL Endpoint configured properly in Preferences->Data Processing (\"";
				errstr += globalpreferences->pubchemsparqlendpoint;
				errstr += "\") ?";
				msgBox.setText(errstr);
				msgBox.exec();

				progress->cancel();
			}
		}

		xmlresult = response->readAll().toStdString();
		//cout << xmlresult << endl;

		xmlresults.push_back(xmlresult);

		response->deleteLater();

		if (progress->wasCanceled()) {
			break;
		}
	}

	if (progress->wasCanceled()) {
		pubchemsearchwidget->setHTML("");

		delete progress;

		return;
	}

	for (size_t i = 0; i < xmlresults.size(); i++) {

		XercesDOMParser* parser = new XercesDOMParser();

		MemBufInputSource* membuf = new MemBufInputSource((const XMLByte*)xmlresults[i].c_str(), xmlresults[i].length(), "bufid", false);
		parser->parse(*membuf);

		DOMDocument* document = parser->getDocument();

		DOMElement* root = document->getDocumentElement();

		if (!root) {
			return;
		}

		if (compareElementTagName(root, "sparql")) {

			DOMNode* currentNode1 = root->getFirstChild();
			while (currentNode1) {


				if (currentNode1->getNodeType() == DOMNode::ELEMENT_NODE) {

					DOMElement* currentElement1 = dynamic_cast<xercesc::DOMElement*>(currentNode1);
					if (compareElementTagName(currentElement1, "results")) {

						// childrens of results
						DOMNode* currentNode2 = currentNode1->getFirstChild();
						while (currentNode2) {


							if (currentNode2->getNodeType() == DOMNode::ELEMENT_NODE) {

								DOMElement* currentElement2 = dynamic_cast<xercesc::DOMElement*>(currentNode2);
								if (compareElementTagName(currentElement2, "result")) {

									wformula.push_back(emptystring);
									wtaxon.push_back(emptystring);
									wtaxonlabel.push_back(emptystring);
									wcompound.push_back(emptystring);
									wcompoundlabel.push_back(emptystring);
									wsize++;

									// childrens of result
									DOMNode* currentNode3 = currentNode2->getFirstChild();
									while (currentNode3) {


										if (currentNode3->getNodeType() == DOMNode::ELEMENT_NODE) {

											DOMElement* currentElement3 = dynamic_cast<xercesc::DOMElement*>(currentNode3);
											if (compareElementTagName(currentElement3, "binding")) {

												string name = getAttribute(currentElement3, "name");

												if (name.compare("formula") == 0) {


													// childrens of binding
													DOMNode* currentNode4 = currentNode3->getFirstChild();
													while (currentNode4) {


														if (currentNode4->getNodeType() == DOMNode::ELEMENT_NODE) {

															DOMElement* currentElement4 = dynamic_cast<xercesc::DOMElement*>(currentNode4);
															if (compareElementTagName(currentElement4, "literal")) {

																char* temp = XMLString::transcode(currentElement4->getTextContent());
																string formula(temp);
																XMLString::release(&temp);

																wformula[wsize - 1] = formula;
																//cout << formula << " " << i << endl;

															}

														}


														currentNode4 = currentNode4->getNextSibling();

													}

												}

												if (name.compare("taxonLabel") == 0) {


													// childrens of binding
													DOMNode* currentNode4 = currentNode3->getFirstChild();
													while (currentNode4) {


														if (currentNode4->getNodeType() == DOMNode::ELEMENT_NODE) {

															DOMElement* currentElement4 = dynamic_cast<xercesc::DOMElement*>(currentNode4);
															if (compareElementTagName(currentElement4, "literal")) {

																char* temp = XMLString::transcode(currentElement4->getTextContent());
																string taxonlabel(temp);
																XMLString::release(&temp);

																wtaxonlabel[wsize - 1] = taxonlabel;
																//cout << taxonlabel << " " << i << endl;

															}

														}


														currentNode4 = currentNode4->getNextSibling();

													}


												}

												if (name.compare("taxon") == 0) {


													// childrens of binding
													DOMNode* currentNode4 = currentNode3->getFirstChild();
													while (currentNode4) {


														if (currentNode4->getNodeType() == DOMNode::ELEMENT_NODE) {

															DOMElement* currentElement4 = dynamic_cast<xercesc::DOMElement*>(currentNode4);
															if (compareElementTagName(currentElement4, "uri")) {

																char* temp = XMLString::transcode(currentElement4->getTextContent());
																string taxon(temp);
																XMLString::release(&temp);

																wtaxon[wsize - 1] = taxon;
																//cout << taxon << " " << i << endl;

															}

														}


														currentNode4 = currentNode4->getNextSibling();

													}


												}

												if (name.compare("compoundLabel") == 0) {


													// childrens of binding
													DOMNode* currentNode4 = currentNode3->getFirstChild();
													while (currentNode4) {


														if (currentNode4->getNodeType() == DOMNode::ELEMENT_NODE) {

															DOMElement* currentElement4 = dynamic_cast<xercesc::DOMElement*>(currentNode4);
															if (compareElementTagName(currentElement4, "literal")) {

																char* temp = XMLString::transcode(currentElement4->getTextContent());
																string compoundlabel(temp);
																XMLString::release(&temp);

																wcompoundlabel[wsize - 1] = compoundlabel;
																//cout << compoundlabel << " " << i << endl;

															}

														}


														currentNode4 = currentNode4->getNextSibling();

													}


												}

												if (name.compare("compound") == 0) {


													// childrens of binding
													DOMNode* currentNode4 = currentNode3->getFirstChild();
													while (currentNode4) {


														if (currentNode4->getNodeType() == DOMNode::ELEMENT_NODE) {

															DOMElement* currentElement4 = dynamic_cast<xercesc::DOMElement*>(currentNode4);
															if (compareElementTagName(currentElement4, "uri")) {

																char* temp = XMLString::transcode(currentElement4->getTextContent());
																string compound(temp);
																XMLString::release(&temp);

																wcompound[wsize - 1] = compound;
																//cout << compound << " " << i << endl;

															}

														}


														currentNode4 = currentNode4->getNextSibling();

													}


												}

											}

										}


										currentNode3 = currentNode3->getNextSibling();

									}


								}

							}


							currentNode2 = currentNode2->getNextSibling();

						}


					}

				}


				currentNode1 = currentNode1->getNextSibling();

			}


		}

		delete membuf;
		delete parser;

	}

	progress->setValue((int)queries.size());

	if (progress->wasCanceled()) {
		pubchemsearchwidget->setHTML("");

		delete progress;

		return;
	}

	for (size_t i = 0; i < wformula.size(); i++) {
		wformula[i] = addOnesToFormula(wformula[i]);
	}

	map<string, set<string> > reducedwformulamap;

	for (size_t i = 0; i < wformula.size(); i++) {
		if (!wtaxon[i].empty()) {
			reducedwformulamap[wformula[i]].insert(wtaxon[i]);
		}
		else {
			pchemresults[wformula[i]] = 0;
		}
	}

	for (auto& it : reducedwformulamap) {
		pchemresults[it.first] = (int)it.second.size();
	}

	if (!errormsg) {
		outhtml << "<div>The search process has been completed successfully !</div>";
	}
	else {
		pubchemsearchwidget->setHTML(outhtml.str());
		delete progress;
		return;
	}

	outhtml << "<div><br/>---<br/></div>";

	map<string, multimap<string, string> > taxonsmap;

	map<string, string> compoundlabelmap;
	map<string, string> taxonlabelmap;

	for (size_t i = 0; i < wformula.size(); i++) {
		if (!wtaxon[i].empty()) {
			taxonsmap[wformula[i]].insert(std::pair<string, string>(wcompound[i], wtaxon[i]));
			compoundlabelmap[wcompound[i]] = wcompoundlabel[i];
			taxonlabelmap[wtaxon[i]] = wtaxonlabel[i];
		}
	}

	string link;

	for (auto& it : invertedmultimap) {
		tmpstr = it.second.substr(0, it.second.find(","));

		if (taxonsmap[tmpstr].size() > 0) {
			link = "https://pubchem.ncbi.nlm.nih.gov/#query=" + tmpstr;

			outhtml << "<div>";
			outhtml << std::fixed << std::setprecision(6);
			outhtml << "m/z " << it.first << ", " << it.second << ", <a href=\"" << link << "\">" << link << "</a>";
			outhtml << "<br/>";

			set<string> ctmp;
			set<string> ttmp;

			for (auto& it2 : taxonsmap[tmpstr]) {
				ctmp.insert(it2.first);
				ttmp.insert(it2.second);
			}

			if ((ctmp.size() > 0) && ((ttmp.size() > 0))) {
				outhtml << ttmp.size();
				if (ttmp.size() > 1) {
					outhtml << " taxa were associated with ";
				}
				else {
					outhtml << " taxon was associated with ";
				}
				outhtml << ctmp.size();
				if (ctmp.size() > 1) {
					outhtml << " compounds";
				}
				else {
					outhtml << " compound";
				}

				outhtml << "<br/>";
			}

			size_t tmpidpos;
			string tmpidtaxon;
			string tmpidlabel;

			for (auto& it2 : taxonsmap[tmpstr]) {
				tmpidpos = it2.second.rfind('/');
				tmpidtaxon.clear();
				if (tmpidpos != string::npos) {
					tmpidtaxon = it2.second.substr(tmpidpos + 1);
				}

				tmpidpos = it2.first.rfind('/');
				tmpidlabel.clear();
				if (tmpidpos != string::npos) {
					tmpidlabel = it2.first.substr(tmpidpos + 1);
				}
				outhtml << "<a href=\"" << it2.second << "\">" << tmpidtaxon << "</a>, <a href=\"" << it2.first << "\">" << tmpidlabel << "</a>; ";
				outhtml << taxonlabelmap[it2.second] << ", " << compoundlabelmap[it2.first] << "<br/>";
			}
			outhtml << "</div>";
		}
	}

	for (int i = 0; i < proxymodel->rowCount(); i++) {
		itemname = peakstablemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, formulacol)));
		pchemres = peakstablemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, pchemcol)));

		if (itemname && pchemres) {
			if (pchemresults.count(itemname->text().toStdString()) == 1) {
				pchemres->setData(QVariant::fromValue(pchemresults[itemname->text().toStdString()]), Qt::DisplayRole);
			}
			else {
				pchemres->setData("", Qt::DisplayRole);
			}
		}
	}

	pubchemsearchwidget->setHTML(outhtml.str());

	delete progress;
}


void cFormulaPredictor::searchPubChemReferencesOnlineForFormula(bool searchkeywords) {
	ostringstream outhtml;
	bool errormsg = false;

	int formulacol = 0;
	int mzcol = 1;
	int pchemcol = 5;

	set<string> formulas;
	QStandardItem* itemname;
	QStandardItem* itemmz;
	QStandardItem* pchemres;

	multimap<double, string> invertedmultimap;

	pchemresults.clear();

	string tmpstr;

	multimap<string, string> formulatocid;

	for (int i = 0; i < proxymodel->rowCount(); i++) {
		itemname = peakstablemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, formulacol)));
		if (itemname) {
			formulas.insert(itemname->text().toStdString());

			itemmz = peakstablemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, mzcol)));
			if (itemmz) {
				invertedmultimap.insert(make_pair(itemmz->data(Qt::DisplayRole).toDouble(), itemname->text().toStdString()));
			}
		}
	}

	if (formulas.size() == 0) {
		return;
	}

	const int limit = 1000;

	if (formulas.size() > limit) {
		QMessageBox msgBox;
		QString errstr = "The maximum number of formulas to be searched is " + QVariant(limit).toString() + ". You generated " + QVariant((int)formulas.size()).toString() + " formulas. ";
		errstr += "Please, optimize the search settings.";
		msgBox.setText(errstr);
		msgBox.exec();
		return;
	}

	vector<QString> xkeywords;

	if (searchkeywords) {
		bool ok;
		QString text = QInputDialog::getText(this, tr("Enter keywords..."), tr("Enter keywords (comma separated):"), QLineEdit::Normal, lastkeywordspubchem, &ok);

		if (ok && !text.isEmpty()) {

			lastkeywordspubchem = text;

			string inputtext = text.trimmed().toStdString();
			string tmpkw;

			for (auto& it : inputtext) {
				if ((it == ' ') || (it == '\n') || (it == '\t')) {
					continue;
				}
				if (it == ',') {
					if (tmpkw.size() > 0) {
						xkeywords.push_back(tmpkw.c_str());
						tmpkw.clear();
					}
				}
				else {
					tmpkw.push_back(it);
				}
			}

			if (tmpkw.size() > 0) {
				xkeywords.push_back(tmpkw.c_str());
			}

			for (int i = 0; i < xkeywords.size(); i++) {
				xkeywords[i] = xkeywords[i].toLower();
			}

			if (xkeywords.size() == 0) {
				QMessageBox msgBox;
				QString errstr = "The search could not be performed because no valid keywords were entered.";
				msgBox.setText(errstr);
				msgBox.exec();
				return;
			}

		}
		else {
			return;
		}
	}

	//bool allempty = true;

	int maxthreadsbackup = QThreadPool::globalInstance()->maxThreadCount();
	int maxparallelqueries = 1;

	QThreadPool::globalInstance()->setMaxThreadCount(maxparallelqueries);

	vector<string> formulastringvector;
	string formulastring;
	int formulacnt = 0;

	for (auto& it : formulas) {
		if (!formulastring.empty()) {
			formulastring += ",";
		}
		formulastring += "%22";
		formulastring += removeOnesFromFormula(it, "");
		formulastring += "%22";
		formulacnt++;
		if (formulacnt % 50 == 0) {
			formulastringvector.push_back(formulastring);
			formulastring.clear();
		}
	}

	if (!formulastring.empty()) {
		formulastringvector.push_back(formulastring);
		formulastring.clear();
	}

	//for (auto& it : formulastringvector) {
	//	cout << it << endl;
	//}

	QProgressDialog firstdialog("Searching compound identifiers...", "Cancel", 0, (int)formulastringvector.size(), this);
	firstdialog.setMinimumWidth(250);
	cEventFilter firstfilter;
	firstdialog.installEventFilter(&firstfilter);
	firstdialog.setMinimumDuration(0);
	firstdialog.setWindowModality(Qt::ApplicationModal);
	firstdialog.setValue(0);

	QFutureWatcher<string> firstfuturewatcher;
	QObject::connect(&firstfuturewatcher, SIGNAL(finished()), &firstdialog, SLOT(reset()));
	QObject::connect(&firstdialog, SIGNAL(canceled()), &firstfuturewatcher, SLOT(cancel()));
	QObject::connect(&firstfuturewatcher, SIGNAL(progressRangeChanged(int, int)), &firstdialog, SLOT(setRange(int, int)));
	QObject::connect(&firstfuturewatcher, SIGNAL(progressValueChanged(int)), &firstdialog, SLOT(setValue(int)));

	QFuture<string> firstfuture = QtConcurrent::mapped(formulastringvector.begin(), formulastringvector.end(), cPubChemRDFRESTCIDReader());

	firstfuturewatcher.setFuture(firstfuture);

	firstdialog.exec();

	if (firstfuturewatcher.isCanceled()) {
		QThreadPool::globalInstance()->clear();
	}

	firstfuturewatcher.waitForFinished();

	if (!firstfuturewatcher.isCanceled()) {

		cPubChemRDFRESTCIDReader pubchemformulareader;
		multimap<string, string> reducedcids;

		string firstfutureresult;
		size_t tmpformulapos;
		string tmpformulacid;

		for (int i = 0; i < (int)formulastringvector.size(); i++) {
			reducedcids.clear();
			firstfutureresult = firstfuture.resultAt(i);

			if (firstfutureresult.substr(0, 5).compare("Error") == 0) {
				outhtml << "<div>" << firstfutureresult << "</div>" << endl;
				errormsg = true;

				firstfutureresult.clear();
				break;
			}

			pubchemformulareader.getReducedCIDs(firstfutureresult, reducedcids);

			for (const auto& it : reducedcids) {
				//cout << it.first << " " << it.second << endl;

				tmpformulapos = it.second.rfind('/');
				if (tmpformulapos != string::npos) {
					tmpformulacid = it.second.substr(tmpformulapos + 1);
					formulatocid.insert(make_pair(addOnesToFormula(it.first), tmpformulacid));
				}
			}
		}

		string compoundstring;

		int compoundcnt = 0;
		vector<string> compoundstringvector;

		for (const auto& it : formulatocid) {
			if (!compoundstring.empty()) {
				compoundstring += ",";
			}
			compoundstring += "compound:";
			compoundstring += it.second;
			compoundcnt++;
			if (compoundcnt % 100 == 0) {
				compoundstringvector.push_back(compoundstring);
				compoundstring.clear();
			}
		}

		if (!compoundstring.empty()) {
			compoundstringvector.push_back(compoundstring);
			compoundstring.clear();
		}

		//for (auto& it : compoundstringvector) {
		//	cout << it << endl;
		//}

		QProgressDialog seconddialog("Searching references...", "Cancel", 0, (int)compoundstringvector.size(), this);
		seconddialog.setMinimumWidth(250);
		cEventFilter secondfilter;
		seconddialog.installEventFilter(&secondfilter);
		seconddialog.setMinimumDuration(0);
		seconddialog.setWindowModality(Qt::ApplicationModal);
		seconddialog.setValue(0);

		QFutureWatcher<string> secondfuturewatcher;
		QObject::connect(&secondfuturewatcher, SIGNAL(finished()), &seconddialog, SLOT(reset()));
		QObject::connect(&seconddialog, SIGNAL(canceled()), &secondfuturewatcher, SLOT(cancel()));
		QObject::connect(&secondfuturewatcher, SIGNAL(progressRangeChanged(int, int)), &seconddialog, SLOT(setRange(int, int)));
		QObject::connect(&secondfuturewatcher, SIGNAL(progressValueChanged(int)), &seconddialog, SLOT(setValue(int)));

		QFuture<string> secondfuture = QtConcurrent::mapped(compoundstringvector.begin(), compoundstringvector.end(), cPubChemRDFRESTReferenceReader());

		secondfuturewatcher.setFuture(secondfuture);

		seconddialog.exec();

		if (secondfuturewatcher.isCanceled()) {
			QThreadPool::globalInstance()->clear();
		}

		secondfuturewatcher.waitForFinished();

		if (!secondfuturewatcher.isCanceled()) {

			cPubChemRDFRESTReferenceReader pubchemreferencereader;
			multimap<string, string> reducedreferences;

			map<string, multimap<string, string> > referencesmap;
			string secondfutureresult;

			//bool servererror = false;
			string tmpcid1;
			string tmpcid2;
			size_t tmpcidpos;

			for (int i = 0; i < (int)compoundstringvector.size(); i++) {
				reducedreferences.clear();
				secondfutureresult = secondfuture.resultAt(i);

				if (secondfutureresult.substr(0, 5).compare("Error") == 0) {
					outhtml << "<div>" << secondfutureresult << "</div>" << endl;
					errormsg = true;

					secondfutureresult.clear();
					break;
				}

				pubchemreferencereader.getReducedReferences(secondfutureresult, reducedreferences);

				for (const auto& it : formulatocid) {
					for (const auto& it2 : reducedreferences) {
						//cout << it.first << " " << it.second << " " << it2.first << " " << it2.second << endl;

						tmpcid1 = it.second;
						tmpcid2.clear();
						tmpcidpos = it2.first.rfind('/');
						if (tmpcidpos != string::npos) {
							tmpcid2 = it2.first.substr(tmpcidpos + 1);
						}
						if (tmpcid1.compare(tmpcid2) == 0) {
							referencesmap[it.first].insert(make_pair(it2.first, it2.second));
						}
					}
				}
			}

			set<string> compoundset;
			set<string> referenceset;

			for (auto& it : referencesmap) {
				for (auto& it2 : it.second) {
					compoundset.insert(it2.first);
					referenceset.insert(it2.second);
				}
			}

			size_t tmppos;

			compoundstring.clear();
			compoundstringvector.clear();
			compoundcnt = 0;

			for (auto& it : compoundset) {
				if (!compoundstring.empty()) {
					compoundstring += ",";
				}
				tmppos = it.rfind('/');
				if (tmppos != string::npos) {
					compoundstring += "compound:";
					compoundstring += it.substr(tmppos + 1);
					compoundcnt++;
				}
				if (compoundcnt % 100 == 0) {
					compoundstringvector.push_back(compoundstring);
					compoundstring.clear();
				}
			}

			if (!compoundstring.empty()) {
				compoundstringvector.push_back(compoundstring);
				compoundstring.clear();
			}

			string referencestring;

			int referencecnt = 0;
			vector<string> referencestringvector;

			for (auto& it : referenceset) {
				if (!referencestring.empty()) {
					referencestring += ",";
				}
				tmppos = it.rfind('/');
				if (tmppos != string::npos) {
					referencestring += "reference:";
					referencestring += it.substr(tmppos + 1);
					referencecnt++;
				}
				if (referencecnt % 100 == 0) {
					referencestringvector.push_back(referencestring);
					referencestring.clear();
				}
			}

			if (!referencestring.empty()) {
				referencestringvector.push_back(referencestring);
				referencestring.clear();
			}

			map<string, string> compoundlabelmap;
			map<string, string> referencelabelmap;

			QProgressDialog thirddialog("Searching compound names...", "Cancel", 0, (int)compoundstringvector.size(), this);
			thirddialog.setMinimumWidth(250);
			cEventFilter thirdfilter;
			thirddialog.installEventFilter(&thirdfilter);
			thirddialog.setMinimumDuration(0);
			thirddialog.setWindowModality(Qt::ApplicationModal);
			thirddialog.setValue(0);

			QFutureWatcher<string> thirdfuturewatcher;
			QObject::connect(&thirdfuturewatcher, SIGNAL(finished()), &thirddialog, SLOT(reset()));
			QObject::connect(&thirddialog, SIGNAL(canceled()), &thirdfuturewatcher, SLOT(cancel()));
			QObject::connect(&thirdfuturewatcher, SIGNAL(progressRangeChanged(int, int)), &thirddialog, SLOT(setRange(int, int)));
			QObject::connect(&thirdfuturewatcher, SIGNAL(progressValueChanged(int)), &thirddialog, SLOT(setValue(int)));

			QFuture<string> thirdfuture = QtConcurrent::mapped(compoundstringvector.begin(), compoundstringvector.end(), cPubChemRDFRESTNameReader());

			thirdfuturewatcher.setFuture(thirdfuture);

			thirddialog.exec();

			if (thirdfuturewatcher.isCanceled()) {
				QThreadPool::globalInstance()->clear();
			}

			thirdfuturewatcher.waitForFinished();

			if (!thirdfuturewatcher.isCanceled()) {

				cPubChemRDFRESTNameReader pubchemnamereader;
				multimap<string, string> reducedcompoundnames;

				string thirdfutureresult;

				for (int i = 0; i < compoundstringvector.size(); i++) {
					reducedcompoundnames.clear();
					thirdfutureresult = thirdfuture.resultAt(i);

					if (thirdfutureresult.substr(0, 5).compare("Error") == 0) {
						outhtml << "<div>" << thirdfutureresult << "</div>" << endl;
						errormsg = true;

						thirdfutureresult.clear();
						break;
					}

					pubchemnamereader.getReducedNames(thirdfutureresult, reducedcompoundnames);

					compoundlabelmap.insert(reducedcompoundnames.begin(), reducedcompoundnames.end());
				}

				QProgressDialog fourthdialog("Searching reference titles...", "Cancel", 0, (int)referencestringvector.size(), this);
				fourthdialog.setMinimumWidth(250);
				cEventFilter fourthfilter;
				fourthdialog.installEventFilter(&fourthfilter);
				fourthdialog.setMinimumDuration(0);
				fourthdialog.setWindowModality(Qt::ApplicationModal);
				fourthdialog.setValue(0);

				QFutureWatcher<string> fourthfuturewatcher;
				QObject::connect(&fourthfuturewatcher, SIGNAL(finished()), &fourthdialog, SLOT(reset()));
				QObject::connect(&fourthdialog, SIGNAL(canceled()), &fourthfuturewatcher, SLOT(cancel()));
				QObject::connect(&fourthfuturewatcher, SIGNAL(progressRangeChanged(int, int)), &fourthdialog, SLOT(setRange(int, int)));
				QObject::connect(&fourthfuturewatcher, SIGNAL(progressValueChanged(int)), &fourthdialog, SLOT(setValue(int)));

				QFuture<string> fourthfuture = QtConcurrent::mapped(referencestringvector.begin(), referencestringvector.end(), cPubChemRDFRESTReferenceTitleReader());

				fourthfuturewatcher.setFuture(fourthfuture);

				fourthdialog.exec();

				if (fourthfuturewatcher.isCanceled()) {
					QThreadPool::globalInstance()->clear();
				}

				fourthfuturewatcher.waitForFinished();

				if (!fourthfuturewatcher.isCanceled()) {

					cPubChemRDFRESTReferenceTitleReader pubchemreferencetitlereader;
					multimap<string, string> reducedreferencetitles;

					string fourthfutureresult;

					for (int i = 0; i < referencestringvector.size(); i++) {
						reducedreferencetitles.clear();
						fourthfutureresult = fourthfuture.resultAt(i);

						if (fourthfutureresult.substr(0, 5).compare("Error") == 0) {
							outhtml << "<div>" << fourthfutureresult << "</div>" << endl;
							errormsg = true;

							fourthfutureresult.clear();
							break;
						}

						pubchemreferencetitlereader.getReducedReferences(fourthfutureresult, reducedreferencetitles);

						referencelabelmap.insert(reducedreferencetitles.begin(), reducedreferencetitles.end());
					}

					if (!errormsg) {
						outhtml << "<div>The search process has been completed successfully !</div>";
					}
					else {
						QThreadPool::globalInstance()->setMaxThreadCount(maxthreadsbackup);
						pubchemsearchwidget->setHTML(outhtml.str());
						return;
					}

					map<string, set<string> > reducedwformulamap;

					for (auto& it : referencesmap) {
						for (auto& it2 : it.second) {
							reducedwformulamap[it.first].insert(it2.second);
						}
					}

					map<string, string> keywordsresultsmap;

					if (searchkeywords) {

						size_t pos;

						vector<string> reducedwformula;
						vector<QString> reducedwtext;

						for (auto& it : reducedwformulamap) {
							reducedwformula.push_back(it.first);
							reducedwtext.push_back("");

							for (auto& it2 : it.second) {
								if (!reducedwtext.back().toStdString().empty()) {
									reducedwtext.back() += " ";
								}
								reducedwtext.back() += referencelabelmap[it2].c_str();
							}
						}

						for (size_t i = 0; i < reducedwtext.size(); i++) {
							reducedwtext[i] = reducedwtext[i].toLower();
						}

						vector< vector<int> > xscores;
						xscores.resize(reducedwformula.size());

						for (size_t i = 0; i < xscores.size(); i++) {
							xscores[i].resize(xkeywords.size());
						}

						for (size_t i = 0; i < xscores.size(); i++) {
							for (size_t j = 0; j < xkeywords.size(); j++) {
								pos = reducedwtext[i].toStdString().find(xkeywords[j].toStdString());
								if (pos != string::npos) {
									xscores[i][j] = 1;
								}
								else {
									xscores[i][j] = 0;
								}
							}
						}

						int numofkeywords;
						for (size_t i = 0; i < xscores.size(); i++) {
							numofkeywords = 0;
							for (size_t j = 0; j < xscores[i].size(); j++) {
								if (xscores[i][j] > 0) {
									numofkeywords++;
								}
							}
							if (pchemresults.count(reducedwformula[i]) == 1) {
								if (numofkeywords > pchemresults[reducedwformula[i]]) {
									pchemresults[reducedwformula[i]] = numofkeywords;
								}
							}
							else {
								//if (numofkeywords > 0) {
									pchemresults.insert(make_pair(reducedwformula[i], numofkeywords));
								//}
							}

							for (auto& it : formulatocid) {
								if (pchemresults.count(it.first) == 0) {
									pchemresults[it.first] = 0;
								}
							}
						}

						int kwritten;
						string kwstr;
						for (size_t i = 0; i < xscores.size(); i++) {
							kwritten = 0;
							kwstr = "";
							for (size_t j = 0; j < xscores[i].size(); j++) {
								if (xscores[i][j] > 0) {
									if (kwritten > 0) {
										kwstr += ", ";
									}
									kwstr += xkeywords[j].toStdString();
									kwritten++;
								}
							}
							if (kwritten == 0) {
								kwstr += "-";
							}

							if (kwritten == 1) {
								kwstr = to_string(kwritten) + " keyword was found: " + kwstr;
							}
							else {
								kwstr = to_string(kwritten) + " keywords were found: " + kwstr;
							}

							keywordsresultsmap.insert(make_pair(reducedwformula[i], kwstr));
						}

						outhtml << "<div>The following keywords were searched in reference titles associated with molecular formulas:<br/>";
						for (size_t i = 0; i < xkeywords.size(); i++) {
							outhtml << "'" << xkeywords[i].toStdString() << "'" << "<br/>";
						}
						outhtml << "</div>";

					}
					else {

						for (auto& it : reducedwformulamap) {
							pchemresults[it.first] = (int)it.second.size();
						}

						for (auto& it : formulatocid) {
							if (pchemresults.count(it.first) == 0) {
								pchemresults[it.first] = 0;
							}
						}

					}

					outhtml << "<div>---<br/></div>";

					string link;

					for (auto& it : invertedmultimap) {
						tmpstr = it.second.substr(0, it.second.find(","));

						if (referencesmap[tmpstr].size() > 0) {
							link = "https://pubchem.ncbi.nlm.nih.gov/#query=" + tmpstr;

							outhtml << "<div>";
							outhtml << std::fixed << std::setprecision(6);
							outhtml << "m/z " << it.first << ", " << it.second << ", <a href=\"" << link << "\">" << link << "</a>";
							outhtml << "<br/>";

							set<string> ctmp;
							set<string> ttmp;

							for (auto& it2 : referencesmap[tmpstr]) {
								ctmp.insert(it2.first);
								ttmp.insert(it2.second);
							}

							if ((ctmp.size() > 0) && ((ttmp.size() > 0))) {
								outhtml << ctmp.size();
								if (ctmp.size() > 1) {
									outhtml << " compounds were discussed in ";
								}
								else {
									outhtml << " compound was discussed in ";
								}
								outhtml << ttmp.size();
								if (ttmp.size() > 1) {
									outhtml << " references";
								}
								else {
									outhtml << " reference";
								}

								if (searchkeywords) {
									outhtml << " and " << keywordsresultsmap[tmpstr];
								}
								outhtml << "<br/>";
							}

							size_t tmpidpos;
							string tmpidreference;
							string tmpidlabel;

							for (auto& it2 : referencesmap[tmpstr]) {
								tmpidpos = it2.second.rfind('/');
								tmpidreference.clear();
								if (tmpidpos != string::npos) {
									tmpidreference = it2.second.substr(tmpidpos + 1);
								}

								tmpidpos = it2.first.rfind('/');
								tmpidlabel.clear();
								if (tmpidpos != string::npos) {
									tmpidlabel = it2.first.substr(tmpidpos + 1);
								}
								outhtml << "<a href=\"" << it2.first << "\">" << tmpidlabel << "</a>, ref: <a href=\"" << it2.second << "\">" << tmpidreference << "</a>; ";
								outhtml << compoundlabelmap[it2.first] << ", " << referencelabelmap[it2.second] << "<br/>";
							}
							outhtml << "</div>";
						}
					}

				}

			}

		}

	}

	QThreadPool::globalInstance()->setMaxThreadCount(maxthreadsbackup);

	for (int i = 0; i < proxymodel->rowCount(); i++) {
		itemname = peakstablemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, formulacol)));
		pchemres = peakstablemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, pchemcol)));

		if (itemname && pchemres) {
			if (pchemresults.count(itemname->text().toStdString()) == 1) {
				pchemres->setData(QVariant::fromValue(pchemresults[itemname->text().toStdString()]), Qt::DisplayRole);
			}
			else {
				pchemres->setData("", Qt::DisplayRole);
			}
		}
	}

	pubchemsearchwidget->setHTML(outhtml.str());
}


void cFormulaPredictor::searchPubChemReferencesOfflineForFormula(bool searchkeywords) {
	ostringstream outhtml;
	bool errormsg = false;

	int formulacol = 0;
	int mzcol = 1;
	int pchemcol = 5;

	set<string> formulas;
	QStandardItem* itemname;
	QStandardItem* itemmz;
	QStandardItem* pchemres;

	multimap<double, string> invertedmultimap;

	pchemresults.clear();

	string tmpstr;

	for (int i = 0; i < proxymodel->rowCount(); i++) {
		itemname = peakstablemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, formulacol)));
		if (itemname) {
			formulas.insert(itemname->text().toStdString());

			itemmz = peakstablemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, mzcol)));
			if (itemmz) {
				invertedmultimap.insert(make_pair(itemmz->data(Qt::DisplayRole).toDouble(), itemname->text().toStdString()));
			}
		}
	}

	if (formulas.size() == 0) {
		return;
	}

	const int limit = 5000;

	if (formulas.size() > limit) {
		QMessageBox msgBox;
		QString errstr = "The maximum number of formulas to be searched is " + QVariant(limit).toString() + ". You generated " + QVariant((int)formulas.size()).toString() + " formulas. ";
		errstr += "Please, optimize the search settings.";
		msgBox.setText(errstr);
		msgBox.exec();
		return;
	}

	vector<QString> xkeywords;

	if (searchkeywords) {
		bool ok;
		QString text = QInputDialog::getText(this, tr("Enter keywords..."), tr("Enter keywords (comma separated):"), QLineEdit::Normal, lastkeywordspubchem, &ok);

		if (ok && !text.isEmpty()) {

			lastkeywordspubchem = text;

			string inputtext = text.trimmed().toStdString();
			string tmpkw;

			for (auto& it : inputtext) {
				if ((it == ' ') || (it == '\n') || (it == '\t')) {
					continue;
				}
				if (it == ',') {
					if (tmpkw.size() > 0) {
						xkeywords.push_back(tmpkw.c_str());
						tmpkw.clear();
					}
				}
				else {
					tmpkw.push_back(it);
				}
			}

			if (tmpkw.size() > 0) {
				xkeywords.push_back(tmpkw.c_str());
			}

			for (int i = 0; i < xkeywords.size(); i++) {
				xkeywords[i] = xkeywords[i].toLower();
			}

			if (xkeywords.size() == 0) {
				QMessageBox msgBox;
				QString errstr = "The search could not be performed because no valid keywords were entered.";
				msgBox.setText(errstr);
				msgBox.exec();
				return;
			}

		}
		else {
			return;
		}
	}

	vector<string> xformulas;
	for (auto& it : formulas) {
		xformulas.push_back(it);
	}

	vector<string> wformula;
	vector<string> wtitle;
	vector<string> wreference;
	vector<string> wcompound;
	vector<string> wcompoundlabel;
	string emptystring;
	size_t wsize = 0;

	vector<string> queries;
	string query;

	string queryheader;
	string queryfooter;

	bool usepost = true;

	//PREFIX sio: <http://semanticscience.org/resource/>
	//PREFIX dcterms: <http://purl.org/dc/terms/>
	//PREFIX vocab: <http://rdf.ncbi.nlm.nih.gov/pubchem/vocabulary#>

	//SELECT ?formula (COUNT(DISTINCT ?reference) AS ?numberofreferences)
	//WHERE {
	//  VALUES ?formula { "x" }
	//  ?compound sio:SIO_000008 ?descriptor_formula .
	//  ?descriptor_formula sio:SIO_000300 ?formula .
	//  ?reference vocab:discussesAsDerivedByTextMining ?compound ; dcterms:title ?title .
	//}
	//GROUP BY ?formula

	//PREFIX sio: <http://semanticscience.org/resource/>
	//PREFIX dcterms: <http://purl.org/dc/terms/>
	//PREFIX vocab: <http://rdf.ncbi.nlm.nih.gov/pubchem/vocabulary#>

	//SELECT DISTINCT ?formula ?title ?reference
	//WHERE {
	//  VALUES ?formula { "C25H48N6O8" }
	//  ?compound sio:SIO_000008 ?descriptor_formula .
	//  ?descriptor_formula sio:SIO_000300 ?formula .
	//  ?reference vocab:discussesAsDerivedByTextMining ?compound ; dcterms:title ?title .
	//}
	//ORDER BY ?formula

	//PREFIX sio: <http://semanticscience.org/resource/>
	//PREFIX dcterms: <http://purl.org/dc/terms/>
	//PREFIX vocab: <http://rdf.ncbi.nlm.nih.gov/pubchem/vocabulary#>
	//PREFIX skos: <http://www.w3.org/2004/02/skos/core#>

	//SELECT DISTINCT ?formula ?compound ?compoundLabel ?title ?reference
	//WHERE {
	//  VALUES ?formula { "C25H48N6O8" }
	//  ?compound skos:prefLabel ?compoundLabel .
	//  ?compound sio:SIO_000008 ?descriptor_formula .
	//  ?descriptor_formula sio:SIO_000300 ?formula .
	//  ?reference vocab:discussesAsDerivedByTextMining ?compound ; dcterms:title ?title .
	//}
	//ORDER BY ?formula

	//PREFIX sio: <http://semanticscience.org/resource/>
	//PREFIX dcterms: <http://purl.org/dc/terms/>
	//PREFIX vocab: <http://rdf.ncbi.nlm.nih.gov/pubchem/vocabulary#>
	//PREFIX skos: <http://www.w3.org/2004/02/skos/core#>

	//SELECT DISTINCT ?formula ?compound ?compoundLabel ?title ?reference
	//WHERE {
	//  VALUES ?formula { "C25H48N6O8" }
	//  ?descriptor_formula sio:SIO_000300 ?formula .
	//  ?compound sio:SIO_000008 ?descriptor_formula .
	//  OPTIONAL {
	//    ?reference vocab:discussesAsDerivedByTextMining ?compound ; dcterms:title ?title .
	//  }
	//  ?compound skos:prefLabel ?compoundLabel .
	//}
	//ORDER BY ?formula

	queryheader = globalpreferences->pubchemsparqlendpoint.toStdString();
	//queryheader += "?query=PREFIX%20sio%3A%20%3Chttp%3A%2F%2Fsemanticscience.org%2Fresource%2F%3E%0APREFIX%20dcterms%3A%20%3Chttp%3A%2F%2Fpurl.org%2Fdc%2Fterms%2F%3E%0APREFIX%20vocab%3A%20%3Chttp%3A%2F%2Frdf.ncbi.nlm.nih.gov%2Fpubchem%2Fvocabulary%23%3E%0A%0ASELECT%20%3Fformula%20%28COUNT%28DISTINCT%20%3Freference%29%20AS%20%3Fnumberofreferences%29%0AWHERE%20%7B%0A%20%20VALUES%20%3Fformula%20%7B";
	//queryfooter = "%20%7D%0A%20%20%3Fcompound%20sio%3ASIO_000008%20%3Fdescriptor_formula%20.%0A%20%20%3Fdescriptor_formula%20sio%3ASIO_000300%20%3Fformula%20.%0A%20%20%3Freference%20vocab%3AdiscussesAsDerivedByTextMining%20%3Fcompound%20%3B%20dcterms%3Atitle%20%3Ftitle%20.%0A%7D%0AGROUP%20BY%20%3Fformula%0A";

	//queryheader += "?query=PREFIX%20sio%3A%20%3Chttp%3A%2F%2Fsemanticscience.org%2Fresource%2F%3E%0APREFIX%20dcterms%3A%20%3Chttp%3A%2F%2Fpurl.org%2Fdc%2Fterms%2F%3E%0APREFIX%20vocab%3A%20%3Chttp%3A%2F%2Frdf.ncbi.nlm.nih.gov%2Fpubchem%2Fvocabulary%23%3E%0A%0ASELECT%20DISTINCT%20%3Fformula%20%3Ftitle%20%3Freference%0AWHERE%20%7B%0A%20%20VALUES%20%3Fformula%20%7B";
	//queryfooter = "%20%7D%0A%20%20%3Fcompound%20sio%3ASIO_000008%20%3Fdescriptor_formula%20.%0A%20%20%3Fdescriptor_formula%20sio%3ASIO_000300%20%3Fformula%20.%0A%20%20%3Freference%20vocab%3AdiscussesAsDerivedByTextMining%20%3Fcompound%20%3B%20dcterms%3Atitle%20%3Ftitle%20.%0A%7D%0AORDER%20BY%20%3Fformula";

	//queryheader += "?query=PREFIX%20sio%3A%20%3Chttp%3A%2F%2Fsemanticscience.org%2Fresource%2F%3E%0APREFIX%20dcterms%3A%20%3Chttp%3A%2F%2Fpurl.org%2Fdc%2Fterms%2F%3E%0APREFIX%20vocab%3A%20%3Chttp%3A%2F%2Frdf.ncbi.nlm.nih.gov%2Fpubchem%2Fvocabulary%23%3E%0APREFIX%20skos%3A%20%3Chttp%3A%2F%2Fwww.w3.org%2F2004%2F02%2Fskos%2Fcore%23%3E%0A%0ASELECT%20DISTINCT%20%3Fformula%20%3Fcompound%20%3FcompoundLabel%20%3Ftitle%20%3Freference%0AWHERE%20%7B%0A%20%20VALUES%20%3Fformula%20%7B";
	//queryfooter = "%20%7D%0A%20%20%3Fcompound%20skos%3AprefLabel%20%3FcompoundLabel%20.%0A%20%20%3Fcompound%20sio%3ASIO_000008%20%3Fdescriptor_formula%20.%0A%20%20%3Fdescriptor_formula%20sio%3ASIO_000300%20%3Fformula%20.%0A%20%20%3Freference%20vocab%3AdiscussesAsDerivedByTextMining%20%3Fcompound%20%3B%20dcterms%3Atitle%20%3Ftitle%20.%0A%7D%0AORDER%20BY%20%3Fformula";

	queryheader += "?query=%09PREFIX%20sio%3A%20%3Chttp%3A%2F%2Fsemanticscience.org%2Fresource%2F%3E%0A%09PREFIX%20dcterms%3A%20%3Chttp%3A%2F%2Fpurl.org%2Fdc%2Fterms%2F%3E%0A%09PREFIX%20vocab%3A%20%3Chttp%3A%2F%2Frdf.ncbi.nlm.nih.gov%2Fpubchem%2Fvocabulary%23%3E%0A%09PREFIX%20skos%3A%20%3Chttp%3A%2F%2Fwww.w3.org%2F2004%2F02%2Fskos%2Fcore%23%3E%0A%0A%09SELECT%20DISTINCT%20%3Fformula%20%3Fcompound%20%3FcompoundLabel%20%3Ftitle%20%3Freference%0A%09WHERE%20%7B%0A%09%20%20VALUES%20%3Fformula%20%7B";
	queryfooter = "%20%7D%0A%20%20%20%20%20%20%3Fdescriptor_formula%20sio%3ASIO_000300%20%3Fformula%20.%0A%09%20%20%3Fcompound%20sio%3ASIO_000008%20%3Fdescriptor_formula%20.%0A%09%20%20OPTIONAL%20%7B%0A%09%20%20%20%20%3Freference%20vocab%3AdiscussesAsDerivedByTextMining%20%3Fcompound%20%3B%20dcterms%3Atitle%20%3Ftitle%20.%0A%20%20%20%20%20%20%7D%0A%20%20%20%20%20%20%3Fcompound%20skos%3AprefLabel%20%3FcompoundLabel%20.%0A%09%7D%0A%09ORDER%20BY%20%3Fformula";

	query = queryheader;
	for (size_t i = 0; i < xformulas.size(); i++) {
		if (usepost) {
			if ((i > 0) && (i % 100 == 0)) {
				query += queryfooter;
				queries.push_back(query);
				query = queryheader;
			}
		}
		else {
			if ((i > 0) && (i % 10 == 0)) {
				query += queryfooter;
				queries.push_back(query);
				query = queryheader;
			}
		}

		query += "%20%22";
		query += removeOnesFromFormula(xformulas[i], "");
		query += "%22";
	}

	query += queryfooter;
	queries.push_back(query);

	vector<string> xmlresults;
	string xmlresult;

	QProgressDialog* progress;
	cEventFilter filter;

	progress = new QProgressDialog("Searching...", "Cancel", 0, (int)queries.size(), this);
	progress->setMinimumWidth(250);
	progress->installEventFilter(&filter);
	progress->setMinimumDuration(0);
	progress->setWindowModality(Qt::ApplicationModal);
	progress->setValue(0);

	for (size_t i = 0; i < queries.size(); i++) {
		progress->setValue((int)i);

		QNetworkAccessManager networkmanager;
		QNetworkRequest request;
		QNetworkReply* response;

		if (usepost) {
			QString body = queries[i].substr(queries[i].find('?') + 1).c_str();
			request.setHeader(QNetworkRequest::ContentTypeHeader, "application/x-www-form-urlencoded");
			request.setUrl(QUrl(globalpreferences->pubchemsparqlendpoint.toStdString().c_str()));
			response = networkmanager.post(request, body.toUtf8());
		}
		else {
			request.setUrl(QUrl(queries[i].c_str()));
			response = networkmanager.get(request);
		}

		QEventLoop loop;

		QTimer timer;
		timer.setSingleShot(true);
		timer.start(10000);

		// restart timer, if the response is slow
		QObject::connect(response, &QNetworkReply::readyRead, [&]() {
			timer.start(10000);
			});

		// abort timer
		QObject::connect(&timer, &QTimer::timeout, [&]() {
			if (response->isRunning()) {
				response->abort();
			}
			loop.quit();
			});

		QObject::connect(response, SIGNAL(finished()), &loop, SLOT(quit()));
		loop.exec();

		if (!timer.isActive()) {
			QMessageBox msgBox;
			QString errstr = "Network Error: The server is not responding.\n\nIs the PubChem SPARQL Endpoint configured properly in Preferences->Data Processing (\"";
			errstr += globalpreferences->pubchemsparqlendpoint;
			errstr += "\") ?";
			msgBox.setText(errstr);
			msgBox.exec();

			progress->cancel();
		}
		else {
			timer.stop();

			if (response->error() != QNetworkReply::NoError) {
				QMessageBox msgBox;
				QString errstr = "Network Error: ";
				errstr += response->errorString();
				errstr += ".\n\nIs the PubChem SPARQL Endpoint configured properly in Preferences->Data Processing (\"";
				errstr += globalpreferences->pubchemsparqlendpoint;
				errstr += "\") ?";
				msgBox.setText(errstr);
				msgBox.exec();

				progress->cancel();
			}
		}

		xmlresult = response->readAll().toStdString();
		//cout << xmlresult << endl;

		xmlresults.push_back(xmlresult);

		response->deleteLater();

		if (progress->wasCanceled()) {
			break;
		}
	}

	if (progress->wasCanceled()) {
		pubchemsearchwidget->setHTML("");

		delete progress;

		return;
	}

	for (size_t i = 0; i < xmlresults.size(); i++) {

		XercesDOMParser* parser = new XercesDOMParser();

		MemBufInputSource* membuf = new MemBufInputSource((const XMLByte*)xmlresults[i].c_str(), xmlresults[i].length(), "bufid", false);
		parser->parse(*membuf);

		DOMDocument* document = parser->getDocument();

		DOMElement* root = document->getDocumentElement();

		if (!root) {
			return;
		}

		if (compareElementTagName(root, "sparql")) {

			DOMNode* currentNode1 = root->getFirstChild();
			while (currentNode1) {


				if (currentNode1->getNodeType() == DOMNode::ELEMENT_NODE) {

					DOMElement* currentElement1 = dynamic_cast<xercesc::DOMElement*>(currentNode1);
					if (compareElementTagName(currentElement1, "results")) {

						// childrens of results
						DOMNode* currentNode2 = currentNode1->getFirstChild();
						while (currentNode2) {


							if (currentNode2->getNodeType() == DOMNode::ELEMENT_NODE) {

								DOMElement* currentElement2 = dynamic_cast<xercesc::DOMElement*>(currentNode2);
								if (compareElementTagName(currentElement2, "result")) {

									wformula.push_back(emptystring);
									wtitle.push_back(emptystring);
									wreference.push_back(emptystring);
									wcompound.push_back(emptystring);
									wcompoundlabel.push_back(emptystring);
									wsize++;

									// childrens of result
									DOMNode* currentNode3 = currentNode2->getFirstChild();
									while (currentNode3) {


										if (currentNode3->getNodeType() == DOMNode::ELEMENT_NODE) {

											DOMElement* currentElement3 = dynamic_cast<xercesc::DOMElement*>(currentNode3);
											if (compareElementTagName(currentElement3, "binding")) {

												string name = getAttribute(currentElement3, "name");

												if (name.compare("formula") == 0) {


													// childrens of binding
													DOMNode* currentNode4 = currentNode3->getFirstChild();
													while (currentNode4) {


														if (currentNode4->getNodeType() == DOMNode::ELEMENT_NODE) {

															DOMElement* currentElement4 = dynamic_cast<xercesc::DOMElement*>(currentNode4);
															if (compareElementTagName(currentElement4, "literal")) {

																char* temp = XMLString::transcode(currentElement4->getTextContent());
																string formula(temp);
																XMLString::release(&temp);

																wformula[wsize - 1] = formula;
																//cout << formula << " " << i << endl;

															}

														}


														currentNode4 = currentNode4->getNextSibling();

													}

												}

												if (name.compare("title") == 0) {


													// childrens of binding
													DOMNode* currentNode4 = currentNode3->getFirstChild();
													while (currentNode4) {


														if (currentNode4->getNodeType() == DOMNode::ELEMENT_NODE) {

															DOMElement* currentElement4 = dynamic_cast<xercesc::DOMElement*>(currentNode4);
															if (compareElementTagName(currentElement4, "literal")) {

																char* temp = XMLString::transcode(currentElement4->getTextContent());
																string title(temp);
																XMLString::release(&temp);

																title.erase(remove_if(title.begin(), title.end(), [](unsigned char c) { return !std::isprint(c); }), title.end());
																wtitle[wsize - 1] = title;
																//cout << title << " " << i << endl;

															}

														}


														currentNode4 = currentNode4->getNextSibling();

													}


												}

												if (name.compare("reference") == 0) {


													// childrens of binding
													DOMNode* currentNode4 = currentNode3->getFirstChild();
													while (currentNode4) {


														if (currentNode4->getNodeType() == DOMNode::ELEMENT_NODE) {

															DOMElement* currentElement4 = dynamic_cast<xercesc::DOMElement*>(currentNode4);
															if (compareElementTagName(currentElement4, "uri")) {

																char* temp = XMLString::transcode(currentElement4->getTextContent());
																string reference(temp);
																XMLString::release(&temp);

																wreference[wsize - 1] = reference;
																//cout << reference << " " << i << endl;

															}

														}


														currentNode4 = currentNode4->getNextSibling();

													}


												}

												if (name.compare("compoundLabel") == 0) {


													// childrens of binding
													DOMNode* currentNode4 = currentNode3->getFirstChild();
													while (currentNode4) {


														if (currentNode4->getNodeType() == DOMNode::ELEMENT_NODE) {

															DOMElement* currentElement4 = dynamic_cast<xercesc::DOMElement*>(currentNode4);
															if (compareElementTagName(currentElement4, "literal")) {

																char* temp = XMLString::transcode(currentElement4->getTextContent());
																string compoundlabel(temp);
																XMLString::release(&temp);

																wcompoundlabel[wsize - 1] = compoundlabel;
																//cout << compoundlabel << " " << i << endl;

															}

														}


														currentNode4 = currentNode4->getNextSibling();

													}


												}

												if (name.compare("compound") == 0) {


													// childrens of binding
													DOMNode* currentNode4 = currentNode3->getFirstChild();
													while (currentNode4) {


														if (currentNode4->getNodeType() == DOMNode::ELEMENT_NODE) {

															DOMElement* currentElement4 = dynamic_cast<xercesc::DOMElement*>(currentNode4);
															if (compareElementTagName(currentElement4, "uri")) {

																char* temp = XMLString::transcode(currentElement4->getTextContent());
																string compound(temp);
																XMLString::release(&temp);

																wcompound[wsize - 1] = compound;
																//cout << compound << " " << i << endl;

															}

														}


														currentNode4 = currentNode4->getNextSibling();

													}


												}

											}

										}


										currentNode3 = currentNode3->getNextSibling();

									}


								}

							}


							currentNode2 = currentNode2->getNextSibling();

						}


					}

				}


				currentNode1 = currentNode1->getNextSibling();

			}


		}

		delete membuf;
		delete parser;

	}

	progress->setValue((int)queries.size());

	if (progress->wasCanceled()) {
		pubchemsearchwidget->setHTML("");

		delete progress;

		return;
	}

	for (size_t i = 0; i < wformula.size(); i++) {
		wformula[i] = addOnesToFormula(wformula[i]);
	}

	map<string, string> keywordsresultsmap;

	if (searchkeywords) {

		size_t pos;

		vector<string> reducedwformula;
		vector<QString> reducedwtext;

		for (int i = 0; i < wformula.size(); i++) {

			if (!wreference[i].empty()) {

				if ((reducedwformula.size() > 0) && (reducedwformula.back().compare(wformula[i]) == 0)) {
					reducedwtext.back() += " ";
					reducedwtext.back() += wtitle[i].c_str();
				}
				else {
					reducedwformula.push_back(wformula[i]);
					reducedwtext.push_back(wtitle[i].c_str());
				}

			}
			else {

				pchemresults[wformula[i]] = 0;

			}

		}

		for (size_t i = 0; i < reducedwtext.size(); i++) {
			reducedwtext[i] = reducedwtext[i].toLower();
		}

		vector< vector<int> > xscores;
		xscores.resize(reducedwformula.size());

		for (size_t i = 0; i < xscores.size(); i++) {
			xscores[i].resize(xkeywords.size());
		}

		for (size_t i = 0; i < xscores.size(); i++) {
			for (size_t j = 0; j < xkeywords.size(); j++) {
				pos = reducedwtext[i].toStdString().find(xkeywords[j].toStdString());
				if (pos != string::npos) {
					xscores[i][j] = 1;
				}
				else {
					xscores[i][j] = 0;
				}
			}
		}

		int numofkeywords;
		for (size_t i = 0; i < xscores.size(); i++) {
			numofkeywords = 0;
			for (size_t j = 0; j < xscores[i].size(); j++) {
				if (xscores[i][j] > 0) {
					numofkeywords++;
				}
			}
			if (pchemresults.count(reducedwformula[i]) == 1) {
				if (numofkeywords > pchemresults[reducedwformula[i]]) {
					pchemresults[reducedwformula[i]] = numofkeywords;
				}
			}
			else {
				//if (numofkeywords > 0) {
					pchemresults.insert(make_pair(reducedwformula[i], numofkeywords));
				//}
			}
		}

		int kwritten;
		string kwstr;
		for (size_t i = 0; i < xscores.size(); i++) {
			kwritten = 0;
			kwstr = "";
			for (size_t j = 0; j < xscores[i].size(); j++) {
				if (xscores[i][j] > 0) {
					if (kwritten > 0) {
						kwstr += ", ";
					}
					kwstr += xkeywords[j].toStdString();
					kwritten++;
				}
			}
			if (kwritten == 0) {
				kwstr += "-";
			}

			if (kwritten == 1) {
				kwstr = to_string(kwritten) + " keyword was found: " + kwstr;
			}
			else {
				kwstr = to_string(kwritten) + " keywords were found: " + kwstr;
			}

			keywordsresultsmap.insert(make_pair(reducedwformula[i], kwstr));
		}

		if (!errormsg) {
			outhtml << "<div>The search process has been completed successfully !</div>";
		}
		else {
			pubchemsearchwidget->setHTML(outhtml.str());
			delete progress;
			return;
		}

		outhtml << "<div>The following keywords were searched in reference titles associated with molecular formulas:<br/>";
		for (size_t i = 0; i < xkeywords.size(); i++) {
			outhtml << "'" << xkeywords[i].toStdString() << "'" << "<br/>";
		}
		outhtml << "</div>";

		outhtml << "<div>---<br/></div>";

	}
	else {

		map<string, set<string> > reducedwformulamap;

		for (size_t i = 0; i < wformula.size(); i++) {
			if (!wreference[i].empty()) {
				reducedwformulamap[wformula[i]].insert(wreference[i]);
			}
			else {
				pchemresults[wformula[i]] = 0;
			}
		}

		for (auto& it : reducedwformulamap) {
			pchemresults[it.first] = (int)it.second.size();
		}

		if (!errormsg) {
			outhtml << "<div>The search process has been completed successfully !</div>";
		}
		else {
			pubchemsearchwidget->setHTML(outhtml.str());
			delete progress;
			return;
		}

		outhtml << "<div><br/>---<br/></div>";

	}

	map<string, multimap<string, string> > referencesmap;

	map<string, string> compoundlabelmap;
	map<string, string> referencelabelmap;

	for (size_t i = 0; i < wformula.size(); i++) {
		if (!wreference[i].empty()) {
			referencesmap[wformula[i]].insert(std::pair<string, string>(wcompound[i], wreference[i]));
			compoundlabelmap[wcompound[i]] = wcompoundlabel[i];
			referencelabelmap[wreference[i]] = wtitle[i];
		}
	}

	string link;

	for (auto& it : invertedmultimap) {
		tmpstr = it.second.substr(0, it.second.find(","));

		if (referencesmap[tmpstr].size() > 0) {
			link = "https://pubchem.ncbi.nlm.nih.gov/#query=" + tmpstr;

			outhtml << "<div>";
			outhtml << std::fixed << std::setprecision(6);
			outhtml << "m/z " << it.first << ", " << it.second << ", <a href=\"" << link << "\">" << link << "</a>";
			outhtml << "<br/>";

			set<string> ctmp;
			set<string> ttmp;

			for (auto& it2 : referencesmap[tmpstr]) {
				ctmp.insert(it2.first);
				ttmp.insert(it2.second);
			}

			if ((ctmp.size() > 0) && ((ttmp.size() > 0))) {
				outhtml << ctmp.size();
				if (ctmp.size() > 1) {
					outhtml << " compounds were discussed in ";
				}
				else {
					outhtml << " compound was discussed in ";
				}
				outhtml << ttmp.size();
				if (ttmp.size() > 1) {
					outhtml << " references";
				}
				else {
					outhtml << " reference";
				}

				if (searchkeywords) {
					outhtml << " and " << keywordsresultsmap[tmpstr];
				}
				outhtml << "<br/>";
			}

			size_t tmpidpos;
			string tmpidreference;
			string tmpidlabel;

			for (auto& it2 : referencesmap[tmpstr]) {
				tmpidpos = it2.second.rfind('/');
				tmpidreference.clear();
				if (tmpidpos != string::npos) {
					tmpidreference = it2.second.substr(tmpidpos + 1);
				}

				tmpidpos = it2.first.rfind('/');
				tmpidlabel.clear();
				if (tmpidpos != string::npos) {
					tmpidlabel = it2.first.substr(tmpidpos + 1);
				}
				outhtml << "<a href=\"" << it2.first << "\">" << tmpidlabel << "</a>, ref: <a href=\"" << it2.second << "\">" << tmpidreference << "</a>; ";
				outhtml << compoundlabelmap[it2.first] << ", " << referencelabelmap[it2.second] << "<br/>";
			}
			outhtml << "</div>";
		}
	}

	for (int i = 0; i < proxymodel->rowCount(); i++) {
		itemname = peakstablemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, formulacol)));
		pchemres = peakstablemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, pchemcol)));

		if (itemname && pchemres) {
			if (pchemresults.count(itemname->text().toStdString()) == 1) {
				pchemres->setData(QVariant::fromValue(pchemresults[itemname->text().toStdString()]), Qt::DisplayRole);
			}
			else {
				pchemres->setData("", Qt::DisplayRole);
			}
		}
	}

	pubchemsearchwidget->setHTML(outhtml.str());

	delete progress;

}


void cFormulaPredictor::searchWikidataKeywordsForFormula() {
	ostringstream outhtml;

	int formulacol = 0;
	int mzcol = 1;
	int wikicol = 6;

	set<string> formulas;
	QStandardItem* itemname;
	//QStandardItem* itemmz;
	QStandardItem* wikires;

	//multimap<double, string> invertedmultimap;

	wikiresults.clear();

	string tmpstr;

	for (int i = 0; i < proxymodel->rowCount(); i++) {
		itemname = peakstablemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, formulacol)));
		if (itemname) {
			formulas.insert(itemname->text().toStdString());

			//itemmz = peakstablemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, mzcol)));
			//if (itemmz) {
			//	invertedmultimap.insert(make_pair(itemmz->data(Qt::DisplayRole).toDouble(), itemname->text().toStdString()));
			//}
		}
	}

	if (formulas.size() == 0) {
		return;
	}

	const int limit = 5000;

	if (formulas.size() > limit) {
		QMessageBox msgBox;
		QString errstr = "The maximum number of formulas to be searched is " + QVariant(limit).toString() + ". You generated " + QVariant((int)formulas.size()).toString() + " formulas. ";
		errstr += "Please, optimize the search settings.";
		msgBox.setText(errstr);
		msgBox.exec();
		return;
	}

	bool ok;
	QString text = QInputDialog::getText(this, tr("Enter keywords..."), tr("Enter keywords (comma separated):"), QLineEdit::Normal, lastkeywordswikidata, &ok);

	if (ok && !text.isEmpty()) {

		lastkeywordswikidata = text;

		vector<QString> xkeywords;

		string inputtext = text.trimmed().toStdString();
		string tmpkw;

		for (auto& it : inputtext) {
			if ((it == ' ') || (it == '\n') || (it == '\t')) {
				continue;
			}
			if (it == ',') {
				if (tmpkw.size() > 0) {
					xkeywords.push_back(tmpkw.c_str());
					tmpkw.clear();
				}
			}
			else {
				tmpkw.push_back(it);
			}
		}

		if (tmpkw.size() > 0) {
			xkeywords.push_back(tmpkw.c_str());
		}

		for (int i = 0; i < xkeywords.size(); i++) {
			xkeywords[i] = xkeywords[i].toLower();
		}

		if (xkeywords.size() == 0) {
			QMessageBox msgBox;
			QString errstr = "The search could not be performed because no valid keywords were entered.";
			msgBox.setText(errstr);
			msgBox.exec();
			return;
		}

		vector<string> xformulas;
		for (auto& it : formulas) {
			xformulas.push_back(it);
		}

		vector<string> wformula;
		vector<string> witem;
		vector<string> witemlabel;
		vector<string> wstatementvaluelabel;
		vector<string> wrefvalue;
		vector<string> wrefvaluelabel;
		vector<string> wrefvalue2;
		vector<string> wrefvaluelabel2;
		string emptystring;
		size_t wsize = 0;

		vector<string> queries;
		string query;

		string queryheader;
		string queryfooter;

		int querytype = 2;
		bool usepost = true;

		if (querytype == 1) {
			// SELECT ?formula ?item ?itemLabel
			// WHERE
			// {
			// VALUES ?formula { "x" "y" "z" }.
			// ?item wdt:P274 ?formula.
			// SERVICE wikibase:label { bd:serviceParam wikibase:language "en". }
			// }

			queryheader = "https://query.wikidata.org/sparql?query=SELECT%20%3Fformula%20%3Fitem%20%3FitemLabel%0AWHERE%0A%7B%0A%20%20VALUES%20%3Fformula%20%7B";
			queryfooter = "%20%7D.%0A%20%20%3Fitem%20wdt%3AP274%20%3Fformula.%0A%20%20SERVICE%20wikibase%3Alabel%20%7B%20bd%3AserviceParam%20wikibase%3Alanguage%20%22en%22.%20%7D%0A%7D";
		}

		if (querytype == 2) {
			// SELECT DISTINCT ?formula ?item ?itemLabel ?statementValueLabel ?refValue ?refValueLabel
			//	WHERE {
			//	  VALUES ?formula { "x" }.
			//	  ?item wdt:P274 ?formula.
			//
			//	  ?item rdfs:label ?itemLabel.
			//	  FILTER(LANG(?itemLabel) = "en")
			//
			//	  ?item ?property ?statement.
			//	  ?statement ?ps ?statementValue.
			//
			//	  ?statementValue rdfs:label ?statementValueLabel.
			//	  FILTER(LANG(?statementValueLabel) = "en")
			//
			//	  OPTIONAL {
			//		?statement prov:wasDerivedFrom ?ref.
			//		?ref ?refProperty ?refValue.
			//		OPTIONAL {
			//		  ?refValue rdfs:label ?refValueLabel.
			//		  FILTER(LANG(?refValueLabel) = "en")
			//		}
			//	  }
			//
			//	  FILTER(REGEX(STR(?statement), "http://www.wikidata.org/entity/statement/Q.*"))
			// }
			// ORDER BY ?formula ?item

			//queryheader = "https://query.wikidata.org/sparql?query=SELECT%20DISTINCT%20%3Fformula%20%3Fitem%20%3FitemLabel%20%3FstatementValueLabel%20%3FrefValue%20%3FrefValueLabel%0AWHERE%20%7B%0A%20%20VALUES%20%3Fformula%20%7B";
			queryheader = "https://query-main.wikidata.org/sparql?query=SELECT%20DISTINCT%20%3Fformula%20%3Fitem%20%3FitemLabel%20%3FstatementValueLabel%20%3FrefValue%20%3FrefValueLabel%0AWHERE%20%7B%0A%20%20VALUES%20%3Fformula%20%7B";
			queryfooter = "%20%7D.%0A%20%20%3Fitem%20wdt%3AP274%20%3Fformula.%0A%20%20%0A%20%20%3Fitem%20rdfs%3Alabel%20%3FitemLabel.%0A%20%20FILTER(LANG(%3FitemLabel)%20%3D%20%22en%22)%0A%0A%20%20%3Fitem%20%3Fproperty%20%3Fstatement.%0A%20%20%3Fstatement%20%3Fps%20%3FstatementValue.%0A%20%20%0A%20%20%3FstatementValue%20rdfs%3Alabel%20%3FstatementValueLabel.%0A%20%20FILTER(LANG(%3FstatementValueLabel)%20%3D%20%22en%22)%0A%20%20%0A%20%20OPTIONAL%20%7B%0A%20%20%20%20%3Fstatement%20prov%3AwasDerivedFrom%20%3Fref.%0A%20%20%20%20%3Fref%20%3FrefProperty%20%3FrefValue.%0A%20%20%20%20OPTIONAL%20%7B%0A%20%20%20%20%20%20%3FrefValue%20rdfs%3Alabel%20%3FrefValueLabel.%0A%20%20%20%20%20%20FILTER(LANG(%3FrefValueLabel)%20%3D%20%22en%22)%0A%20%20%20%20%7D%0A%20%20%7D%20%20%0A%20%20%0A%20%20FILTER(REGEX(STR(%3Fstatement)%2C%20%22http%3A%2F%2Fwww.wikidata.org%2Fentity%2Fstatement%2FQ.*%22))%0A%7D%0AORDER%20BY%20%3Fformula%20%3Fitem";
		}

		query = queryheader;
		for (size_t i = 0; i < xformulas.size(); i++) {
			if (usepost) {
				if ((i > 0) && (i % 100 == 0)) {
					query += queryfooter;
					queries.push_back(query);
					query = queryheader;
				}
			}
			else {
				if ((i > 0) && (i % 10 == 0)) {
					query += queryfooter;
					queries.push_back(query);
					query = queryheader;
				}
			}

			query += "%20%22";
			query += removeOnesFromFormula(xformulas[i], "%E2%82%8");
			query += "%22";
		}

		query += queryfooter;
		queries.push_back(query);

		vector<string> xmlresults;
		string xmlresult;

		QProgressDialog* progress;
		cEventFilter filter;

		progress = new QProgressDialog("Searching...", "Cancel", 0, (int)queries.size(), this);
		progress->setMinimumWidth(250);
		progress->installEventFilter(&filter);
		progress->setMinimumDuration(0);
		progress->setWindowModality(Qt::ApplicationModal);
		progress->setValue(0);

		for (size_t i = 0; i < queries.size(); i++) {
			progress->setValue((int)i);

			QNetworkAccessManager networkmanager;
			QNetworkRequest request;
			QNetworkReply *response;

			if (usepost) {
				QString body = queries[i].substr(queries[i].find('?') + 1).c_str();
				request.setHeader(QNetworkRequest::ContentTypeHeader, "application/x-www-form-urlencoded");
				//request.setUrl(QUrl("https://query.wikidata.org/sparql"));
				request.setUrl(QUrl("https://query-main.wikidata.org/sparql"));
				response = networkmanager.post(request, body.toUtf8());
			}
			else {
				request.setUrl(QUrl(queries[i].c_str()));
				response = networkmanager.get(request);
			}

			QEventLoop loop;
			QObject::connect(response, SIGNAL(finished()), &loop, SLOT(quit()));
			loop.exec();

			xmlresult = response->readAll().toStdString();
			//cout << xmlresult << endl;

			xmlresults.push_back(xmlresult);

			response->deleteLater();

			if (progress->wasCanceled()) {
				break;
			}
		}

		if (progress->wasCanceled()) {
			delete progress;
			return;
		}

		for (size_t i = 0; i < xmlresults.size(); i++) {

			XercesDOMParser* parser = new XercesDOMParser();

			MemBufInputSource* membuf = new MemBufInputSource((const XMLByte*)xmlresults[i].c_str(), xmlresults[i].length(), "bufid", false);
			parser->parse(*membuf);

			DOMDocument* document = parser->getDocument();

			DOMElement* root = document->getDocumentElement();

			if (!root) {
				return;
			}

			if (compareElementTagName(root, "sparql")) {

				DOMNode* currentNode1 = root->getFirstChild();
				while (currentNode1) {


					if (currentNode1->getNodeType() == DOMNode::ELEMENT_NODE) {

						DOMElement* currentElement1 = dynamic_cast<xercesc::DOMElement*>(currentNode1);
						if (compareElementTagName(currentElement1, "results")) {

							// childrens of results
							DOMNode* currentNode2 = currentNode1->getFirstChild();
							while (currentNode2) {


								if (currentNode2->getNodeType() == DOMNode::ELEMENT_NODE) {

									DOMElement* currentElement2 = dynamic_cast<xercesc::DOMElement*>(currentNode2);
									if (compareElementTagName(currentElement2, "result")) {

										wformula.push_back(emptystring);
										witem.push_back(emptystring);
										witemlabel.push_back(emptystring);
										wrefvalue.push_back(emptystring);
										wrefvaluelabel.push_back(emptystring);
										wstatementvaluelabel.push_back(emptystring);
										wsize++;

										// childrens of result
										DOMNode* currentNode3 = currentNode2->getFirstChild();
										while (currentNode3) {


											if (currentNode3->getNodeType() == DOMNode::ELEMENT_NODE) {

												DOMElement* currentElement3 = dynamic_cast<xercesc::DOMElement*>(currentNode3);
												if (compareElementTagName(currentElement3, "binding")) {

													string name = getAttribute(currentElement3, "name");

													if (name.compare("formula") == 0) {


														// childrens of binding
														DOMNode* currentNode4 = currentNode3->getFirstChild();
														while (currentNode4) {


															if (currentNode4->getNodeType() == DOMNode::ELEMENT_NODE) {

																DOMElement* currentElement4 = dynamic_cast<xercesc::DOMElement*>(currentNode4);
																if (compareElementTagName(currentElement4, "literal")) {

																	char* temp = XMLString::transcode(currentElement4->getTextContent());
																	string formula(temp);
																	XMLString::release(&temp);

																	wformula[wsize - 1] = formula;
																	//cout << formula << " " << i << endl;

																}

															}


															currentNode4 = currentNode4->getNextSibling();

														}

													}

													if (name.compare("item") == 0) {


														// childrens of binding
														DOMNode* currentNode4 = currentNode3->getFirstChild();
														while (currentNode4) {


															if (currentNode4->getNodeType() == DOMNode::ELEMENT_NODE) {

																DOMElement* currentElement4 = dynamic_cast<xercesc::DOMElement*>(currentNode4);
																if (compareElementTagName(currentElement4, "uri")) {

																	char* temp = XMLString::transcode(currentElement4->getTextContent());
																	string item(temp);
																	XMLString::release(&temp);

																	witem[wsize - 1] = item;
																	//cout << item << " " << i << endl;

																}

															}


															currentNode4 = currentNode4->getNextSibling();

														}


													}

													if (name.compare("itemLabel") == 0) {


														// childrens of binding
														DOMNode* currentNode4 = currentNode3->getFirstChild();
														while (currentNode4) {


															if (currentNode4->getNodeType() == DOMNode::ELEMENT_NODE) {

																DOMElement* currentElement4 = dynamic_cast<xercesc::DOMElement*>(currentNode4);
																if (compareElementTagName(currentElement4, "literal")) {

																	char* temp = XMLString::transcode(currentElement4->getTextContent());
																	string itemlabel(temp);
																	XMLString::release(&temp);

																	witemlabel[wsize - 1] = itemlabel;
																	//cout << itemlabel << " " << i << endl;

																}

															}


															currentNode4 = currentNode4->getNextSibling();

														}


													}

													if (name.compare("statementValueLabel") == 0) {


														// childrens of binding
														DOMNode* currentNode4 = currentNode3->getFirstChild();
														while (currentNode4) {


															if (currentNode4->getNodeType() == DOMNode::ELEMENT_NODE) {

																DOMElement* currentElement4 = dynamic_cast<xercesc::DOMElement*>(currentNode4);
																if (compareElementTagName(currentElement4, "literal")) {

																	char* temp = XMLString::transcode(currentElement4->getTextContent());
																	string statementvaluelabel(temp);
																	XMLString::release(&temp);

																	wstatementvaluelabel[wsize - 1] = statementvaluelabel;
																	//cout << statementvaluelabel << " " << i << endl;

																}

															}


															currentNode4 = currentNode4->getNextSibling();

														}


													}

													if (name.compare("refValue") == 0) {


														// childrens of binding
														DOMNode* currentNode4 = currentNode3->getFirstChild();
														while (currentNode4) {


															if (currentNode4->getNodeType() == DOMNode::ELEMENT_NODE) {

																DOMElement* currentElement4 = dynamic_cast<xercesc::DOMElement*>(currentNode4);
																if (compareElementTagName(currentElement4, "uri")) {

																	char* temp = XMLString::transcode(currentElement4->getTextContent());
																	string refvalue(temp);
																	XMLString::release(&temp);

																	wrefvalue[wsize - 1] = refvalue;
																	//cout << refvalue << " " << i << endl;

																}

															}


															currentNode4 = currentNode4->getNextSibling();

														}


													}

													if (name.compare("refValueLabel") == 0) {


														// childrens of binding
														DOMNode* currentNode4 = currentNode3->getFirstChild();
														while (currentNode4) {


															if (currentNode4->getNodeType() == DOMNode::ELEMENT_NODE) {

																DOMElement* currentElement4 = dynamic_cast<xercesc::DOMElement*>(currentNode4);
																if (compareElementTagName(currentElement4, "literal")) {

																	char* temp = XMLString::transcode(currentElement4->getTextContent());
																	string refvaluelabel(temp);
																	XMLString::release(&temp);

																	wrefvaluelabel[wsize - 1] = refvaluelabel;
																	//cout << refvaluelabel << " " << i << endl;

																}

															}


															currentNode4 = currentNode4->getNextSibling();

														}


													}

												}

											}


											currentNode3 = currentNode3->getNextSibling();

										}


									}

								}


								currentNode2 = currentNode2->getNextSibling();

							}


						}

					}


					currentNode1 = currentNode1->getNextSibling();

				}


			}

			delete membuf;
			delete parser;

		}

		progress->setValue((int)queries.size());

		if (progress->wasCanceled()) {
			delete progress;
			return;
		}

		size_t pos;
		for (size_t i = 0; i < witem.size(); i++) {
			pos = witem[i].rfind('/');
			if (pos != string::npos) {
				witem[i] = witem[i].substr(pos + 1);
			}
		}

		for (size_t i = 0; i < wformula.size(); i++) {
			wformula[i] = addOnesToFormula(wformula[i]);
		}

		if (querytype == 1) {

			int maxthreadsbackup = QThreadPool::globalInstance()->maxThreadCount();
			int maxparallelqueries = 1;

			QThreadPool::globalInstance()->setMaxThreadCount(maxparallelqueries);

			QProgressDialog firstdialog("Searching...", "Cancel", 0, (int)witem.size(), this);
			firstdialog.setMinimumWidth(250);
			cEventFilter firstfilter;
			firstdialog.installEventFilter(&firstfilter);
			firstdialog.setMinimumDuration(0);
			firstdialog.setWindowModality(Qt::ApplicationModal);
			firstdialog.setValue(0);

			QFutureWatcher<string> firstfuturewatcher;
			QObject::connect(&firstfuturewatcher, SIGNAL(finished()), &firstdialog, SLOT(reset()));
			QObject::connect(&firstdialog, SIGNAL(canceled()), &firstfuturewatcher, SLOT(cancel()));
			QObject::connect(&firstfuturewatcher, SIGNAL(progressRangeChanged(int, int)), &firstdialog, SLOT(setRange(int, int)));
			QObject::connect(&firstfuturewatcher, SIGNAL(progressValueChanged(int)), &firstdialog, SLOT(setValue(int)));

			QFuture<string> firstfuture = QtConcurrent::mapped(witem.begin(), witem.end(), cWikidataReader());

			firstfuturewatcher.setFuture(firstfuture);

			firstdialog.exec();

			if (firstfuturewatcher.isCanceled()) {
				QThreadPool::globalInstance()->clear();
			}

			firstfuturewatcher.waitForFinished();

			vector<string> wcontent;
			wcontent.resize(witem.size());
			string tmp;
			bool tag;

			vector< vector<int> > xscores;
			xscores.resize(witem.size());

			for (size_t i = 0; i < xscores.size(); i++) {
				xscores[i].resize(xkeywords.size());
			}

			if (!firstfuturewatcher.isCanceled()) {

				for (int i = 0; i < firstfuture.resultCount(); i++) {
					pos = firstfuture.resultAt(i).find("<body ");
					if (pos != string::npos) {
						tmp = firstfuture.resultAt(i).substr(pos);

						tag = false;
						for (size_t j = 0; j < tmp.size(); j++) {
							if (tmp[j] == '<') {
								tag = true;
								continue;
							}
							if (tmp[j] == '>') {
								tag = false;
								continue;
							}
							if (tag) {
								continue;
							}
							wcontent[i].push_back(tmp[j]);
						}
					}
					else {
						wcontent[i].clear();
					}
				}

				for (size_t i = 0; i < wcontent.size(); i++) {
					for (size_t j = 0; j < xkeywords.size(); j++) {
						pos = wcontent[i].find(xkeywords[j].toStdString());
						if (pos != string::npos) {
							xscores[i][j] = 1;
						}
						else {
							xscores[i][j] = 0;
						}
					}
				}

				int numofkeywords;
				for (size_t i = 0; i < xscores.size(); i++) {
					numofkeywords = 0;
					for (size_t j = 0; j < xscores[i].size(); j++) {
						if (xscores[i][j] > 0) {
							numofkeywords++;
						}
					}
					if (wikiresults.count(wformula[i]) == 1) {
						if (numofkeywords > wikiresults[wformula[i]]) {
							wikiresults[wformula[i]] = numofkeywords;
						}
					}
					else {
						if (numofkeywords > 0) {
							wikiresults.insert(make_pair(wformula[i], numofkeywords));
						}
					}
				}

				outhtml << "<div>The following keywords were searched in metadata associated with compound:<br/>";
				for (size_t i = 0; i < xkeywords.size(); i++) {
					outhtml << "'" << xkeywords[i].toStdString() << "'" << "<br/>";
				}
				outhtml << "</div><br/>";

				outhtml << "<div>Results:<br/>";

				int kwritten = 0;
				for (size_t i = 0; i < xscores.size(); i++) {
					outhtml << "<div>" << wformula[i] << ", <a href=\"" << witem[i] << "\">" << witem[i] << "</a>, keywords found: ";
					kwritten = 0;
					for (size_t j = 0; j < xscores[i].size(); j++) {
						if (xscores[i][j] > 0) {
							if (kwritten > 0) {
								outhtml << ", ";
							}
							outhtml << xkeywords[j].toStdString();
							kwritten++;
						}
					}
					if (kwritten == 0) {
						outhtml << "-";
					}
					outhtml << "<br/>" << witemlabel[i];
					outhtml << "</div><br/>";
				}

			}

			QThreadPool::globalInstance()->setMaxThreadCount(maxthreadsbackup);

			for (int i = 0; i < proxymodel->rowCount(); i++) {
				itemname = peakstablemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, formulacol)));
				wikires = peakstablemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, wikicol)));

				if (itemname && wikires) {
					if (wikiresults.count(itemname->text().toStdString()) == 1) {
						wikires->setData(QVariant::fromValue(wikiresults[itemname->text().toStdString()]), Qt::DisplayRole);
					}
					else {
						wikires->setData("", Qt::DisplayRole);
					}
				}
			}

			wikidatasearchwidget->setHTML(outhtml.str());

			// to do
			// cache pages

		}

		if (querytype == 2) {

			// get refValueLabel from a secondary graph

			// SELECT DISTINCT ?refValue ?refValueLabel
			//	 WHERE{
			//	 VALUES ?refValue { "x" }.
			//	 ?refValue rdfs:label ?refValueLabel.
			//	 FILTER(LANG(?refValueLabel) = "en")
			// }

			//queryheader = "https://query-scholarly.wikidata.org/sparql?query=SELECT%20DISTINCT%20%3FrefValue%20%3FrefValueLabel%0AWHERE%20%7B%0AVALUES%20%3FrefValue%20%7B";
			//queryfooter = "%20%7D.%0A%3FrefValue%20rdfs%3Alabel%20%3FrefValueLabel.%0AFILTER(LANG(%3FrefValueLabel)%20%3D%20%22en%22)%0A%7D";

			// SELECT DISTINCT ?refValue ?refValueLabel
			//	 WHERE{
			//	 VALUES ?refValue { "x" }.
			//	 ?refValue rdfs:label ?refValueLabel.
			//	 FILTER(LANG(?refValueLabel) = "en")
			//   FILTER REGEX(?refValueLabel, "a|b", "i")
			// }

			queryheader = "https://query-scholarly.wikidata.org/sparql?query=SELECT%20DISTINCT%20%3FrefValue%20%3FrefValueLabel%0AWHERE%20%7B%0AVALUES%20%3FrefValue%20%7B";
			queryfooter = "%20%7D.%0A%3FrefValue%20rdfs%3Alabel%20%3FrefValueLabel.%0AFILTER(LANG(%3FrefValueLabel)%20%3D%20%22en%22)%0AFILTER%20REGEX(%3FrefValueLabel%2C%20%22";

			for (size_t i = 0; i < xkeywords.size(); i++) {
				if (i > 0) {
					queryfooter += "%7C";
				}
				queryfooter += xkeywords[i].toStdString();
			}

			queryfooter += "%22%2C%20%22i%22)%0A%7D";

			queries.clear();

			set<string> wrefvaluefilteredset;
			string tmps;
			for (size_t i = 0; i < wrefvalue.size(); i++) {
				tmps = wrefvalue[i].substr(0, 32);
				if (wrefvaluelabel[i].empty() && (tmps.compare("http://www.wikidata.org/entity/Q") == 0)) {
					tmps = wrefvalue[i].substr(31);
					wrefvaluefilteredset.insert(tmps);
				}
			}

			vector<string> wrefvaluefiltered;
			for (auto& it : wrefvaluefilteredset) {
				wrefvaluefiltered.push_back(it);
			}

			if (wrefvaluefiltered.size() > 0) {

				query = queryheader;
				for (size_t i = 0; i < wrefvaluefiltered.size(); i++) {
					if (usepost) {
						if ((i > 0) && (i % 250 == 0)) {
							query += queryfooter;
							queries.push_back(query);
							query = queryheader;
						}
					}
					else {
						if ((i > 0) && (i % 10 == 0)) {
							query += queryfooter;
							queries.push_back(query);
							query = queryheader;
						}
					}

					query += "%20wd%3A";
					query += wrefvaluefiltered[i];
				}

				query += queryfooter;
				queries.push_back(query);

				xmlresults.clear();

				QProgressDialog* progress2;
				cEventFilter filter2;

				progress2 = new QProgressDialog("Searching...", "Cancel", 0, (int)queries.size(), this);
				progress2->setMinimumWidth(250);
				progress2->installEventFilter(&filter2);
				progress2->setMinimumDuration(0);
				progress2->setWindowModality(Qt::ApplicationModal);
				progress2->setValue(0);

				for (size_t i = 0; i < queries.size(); i++) {
					progress2->setValue((int)i);

					QNetworkAccessManager networkmanager;
					QNetworkRequest request;
					QNetworkReply *response;

					if (usepost) {
						QString body = queries[i].substr(queries[i].find('?') + 1).c_str();
						request.setHeader(QNetworkRequest::ContentTypeHeader, "application/x-www-form-urlencoded");
						request.setUrl(QUrl("https://query-scholarly.wikidata.org/sparql"));
						response = networkmanager.post(request, body.toUtf8());
					}
					else {
						request.setUrl(QUrl(queries[i].c_str()));
						response = networkmanager.get(request);
					}

					QEventLoop loop;
					QObject::connect(response, SIGNAL(finished()), &loop, SLOT(quit()));
					loop.exec();

					xmlresult = response->readAll().toStdString();
					//cout << xmlresult << endl;

					xmlresults.push_back(xmlresult);

					response->deleteLater();

					if (progress2->wasCanceled()) {
						break;
					}
				}

				if (progress2->wasCanceled()) {
					delete progress2;
					return;
				}

				wsize = 0;

				for (size_t i = 0; i < xmlresults.size(); i++) {

					XercesDOMParser* parser = new XercesDOMParser();

					MemBufInputSource* membuf = new MemBufInputSource((const XMLByte*)xmlresults[i].c_str(), xmlresults[i].length(), "bufid", false);
					parser->parse(*membuf);

					DOMDocument* document = parser->getDocument();

					DOMElement* root = document->getDocumentElement();

					if (!root) {
						return;
					}

					if (compareElementTagName(root, "sparql")) {

						DOMNode* currentNode1 = root->getFirstChild();
						while (currentNode1) {


							if (currentNode1->getNodeType() == DOMNode::ELEMENT_NODE) {

								DOMElement* currentElement1 = dynamic_cast<xercesc::DOMElement*>(currentNode1);
								if (compareElementTagName(currentElement1, "results")) {

									// childrens of results
									DOMNode* currentNode2 = currentNode1->getFirstChild();
									while (currentNode2) {


										if (currentNode2->getNodeType() == DOMNode::ELEMENT_NODE) {

											DOMElement* currentElement2 = dynamic_cast<xercesc::DOMElement*>(currentNode2);
											if (compareElementTagName(currentElement2, "result")) {

												wrefvalue2.push_back(emptystring);
												wrefvaluelabel2.push_back(emptystring);
												wsize++;

												// childrens of result
												DOMNode* currentNode3 = currentNode2->getFirstChild();
												while (currentNode3) {


													if (currentNode3->getNodeType() == DOMNode::ELEMENT_NODE) {

														DOMElement* currentElement3 = dynamic_cast<xercesc::DOMElement*>(currentNode3);
														if (compareElementTagName(currentElement3, "binding")) {

															string name = getAttribute(currentElement3, "name");

															if (name.compare("refValue") == 0) {


																// childrens of binding
																DOMNode* currentNode4 = currentNode3->getFirstChild();
																while (currentNode4) {


																	if (currentNode4->getNodeType() == DOMNode::ELEMENT_NODE) {

																		DOMElement* currentElement4 = dynamic_cast<xercesc::DOMElement*>(currentNode4);
																		if (compareElementTagName(currentElement4, "uri")) {

																			char* temp = XMLString::transcode(currentElement4->getTextContent());
																			string refvalue2(temp);
																			XMLString::release(&temp);

																			wrefvalue2[wsize - 1] = refvalue2;
																			//cout << refvalue2 << " " << i << endl;

																		}

																	}


																	currentNode4 = currentNode4->getNextSibling();

																}


															}

															if (name.compare("refValueLabel") == 0) {


																// childrens of binding
																DOMNode* currentNode4 = currentNode3->getFirstChild();
																while (currentNode4) {


																	if (currentNode4->getNodeType() == DOMNode::ELEMENT_NODE) {

																		DOMElement* currentElement4 = dynamic_cast<xercesc::DOMElement*>(currentNode4);
																		if (compareElementTagName(currentElement4, "literal")) {

																			char* temp = XMLString::transcode(currentElement4->getTextContent());
																			string refvaluelabel2(temp);
																			XMLString::release(&temp);

																			wrefvaluelabel2[wsize - 1] = refvaluelabel2;
																			//cout << refvaluelabel2 << " " << i << endl;

																		}

																	}


																	currentNode4 = currentNode4->getNextSibling();

																}


															}

														}

													}


													currentNode3 = currentNode3->getNextSibling();

												}


											}

										}


										currentNode2 = currentNode2->getNextSibling();

									}


								}

							}


							currentNode1 = currentNode1->getNextSibling();

						}


					}

					delete membuf;
					delete parser;

				}

				progress2->setValue((int)queries.size());

				if (progress2->wasCanceled()) {
					delete progress2;
					return;
				}

				map<string, string> refmap;

				for (size_t j = 0; j < wrefvalue2.size(); j++) {
					refmap[wrefvalue2[j]] = wrefvaluelabel2[j];
				}

				for (size_t j = 0; j < wrefvalue.size(); j++) {
					wrefvaluelabel[j] = refmap[wrefvalue[j]];
				}

				delete progress2;

			}

			vector<string> reducedwformula;
			vector<string> reducedwitem;
			vector<string> reducedwitemlabel;
			vector<QString> reducedwtext;
			string tmpstr;

			for (int i = 0; i < witem.size(); i++) {

				if ((reducedwformula.size() > 0) && (reducedwitem.size() > 0) && (reducedwformula.back().compare(wformula[i]) == 0) && (reducedwitem.back().compare(witem[i]) == 0)) {
					reducedwtext.back() += " ";
					reducedwtext.back() += wstatementvaluelabel[i].c_str();
					reducedwtext.back() += " ";
					reducedwtext.back() += wrefvaluelabel[i].c_str();
				}
				else {
					reducedwformula.push_back(wformula[i]);
					reducedwitem.push_back(witem[i]);
					reducedwitemlabel.push_back(witemlabel[i]);

					tmpstr = wstatementvaluelabel[i] + " " + wrefvaluelabel[i];
					reducedwtext.push_back(tmpstr.c_str());
				}

			}

			for (size_t i = 0; i < reducedwtext.size(); i++) {
				reducedwtext[i] = reducedwtext[i].toLower();
			}

			vector< vector<int> > xscores;
			xscores.resize(reducedwitem.size());

			for (size_t i = 0; i < xscores.size(); i++) {
				xscores[i].resize(xkeywords.size());
			}

			for (size_t i = 0; i < xscores.size(); i++) {
				for (size_t j = 0; j < xkeywords.size(); j++) {
					pos = reducedwtext[i].toStdString().find(xkeywords[j].toStdString());
					if (pos != string::npos) {
						xscores[i][j] = 1;
					}
					else {
						xscores[i][j] = 0;
					}
				}
			}

			int numofkeywords;
			for (size_t i = 0; i < xscores.size(); i++) {
				numofkeywords = 0;
				for (size_t j = 0; j < xscores[i].size(); j++) {
					if (xscores[i][j] > 0) {
						numofkeywords++;
					}
				}
				if (wikiresults.count(reducedwformula[i]) == 1) {
					if (numofkeywords > wikiresults[reducedwformula[i]]) {
						wikiresults[reducedwformula[i]] = numofkeywords;
					}
				}
				else {
					//if (numofkeywords > 0) {
						wikiresults.insert(make_pair(reducedwformula[i], numofkeywords));
					//}
				}
			}

			outhtml << "<div>The following keywords were searched in metadata associated with compound:<br/>";
			for (size_t i = 0; i < xkeywords.size(); i++) {
				outhtml << "'" << xkeywords[i].toStdString() << "'" << "<br/>";
			}
			outhtml << "</div><br/>";

			outhtml << "<div>Results:<br/>";

			int kwritten = 0;
			for (size_t i = 0; i < xscores.size(); i++) {
				outhtml << "<div>" << reducedwformula[i] << ", <a href=\"https://www.wikidata.org/wiki/" << reducedwitem[i] << "\">" << reducedwitem[i] << "</a>, keywords found: ";
				kwritten = 0;
				for (size_t j = 0; j < xscores[i].size(); j++) {
					if (xscores[i][j] > 0) {
						if (kwritten > 0) {
							outhtml << ", ";
						}
						outhtml << xkeywords[j].toStdString();
						kwritten++;
					}
				}
				if (kwritten == 0) {
					outhtml << "-";
				}
				outhtml << "<br/>" << reducedwitemlabel[i];
				outhtml << "</div><br/>";
			}

			for (int i = 0; i < proxymodel->rowCount(); i++) {
				itemname = peakstablemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, formulacol)));
				wikires = peakstablemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, wikicol)));

				if (itemname && wikires) {
					if (wikiresults.count(itemname->text().toStdString()) == 1) {
						wikires->setData(QVariant::fromValue(wikiresults[itemname->text().toStdString()]), Qt::DisplayRole);
					}
					else {
						wikires->setData("", Qt::DisplayRole);
					}
				}
			}

			wikidatasearchwidget->setHTML(outhtml.str());

		}

		delete progress;

	}
	else {
		if (ok && text.isEmpty()) {
			QMessageBox msgBox;
			QString errstr = "The search could not be performed because no valid keywords were entered.";
			msgBox.setText(errstr);
			msgBox.exec();
		}
	}

}


void cFormulaPredictor::searchWikidataNamesForFormula() {
	ostringstream outhtml;

	int formulacol = 0;
	int mzcol = 1;
	int wikicol = 6;

	set<string> formulas;
	QStandardItem* itemname;
	//QStandardItem* itemmz;
	QStandardItem* wikires;

	//multimap<double, string> invertedmultimap;

	wikiresults.clear();

	string tmpstr;

	for (int i = 0; i < proxymodel->rowCount(); i++) {
		itemname = peakstablemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, formulacol)));
		if (itemname) {
			formulas.insert(itemname->text().toStdString());

			//itemmz = peakstablemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, mzcol)));
			//if (itemmz) {
			//	invertedmultimap.insert(make_pair(itemmz->data(Qt::DisplayRole).toDouble(), itemname->text().toStdString()));
			//}
		}
	}

	if (formulas.size() == 0) {
		return;
	}

	const int limit = 5000;

	if (formulas.size() > limit) {
		QMessageBox msgBox;
		QString errstr = "The maximum number of formulas to be searched is " + QVariant(limit).toString() + ". You generated " + QVariant((int)formulas.size()).toString() + " formulas. ";
		errstr += "Please, optimize the search settings.";
		msgBox.setText(errstr);
		msgBox.exec();
		return;
	}

	vector<string> xformulas;
	for (auto& it : formulas) {
		xformulas.push_back(it);
	}

	vector<string> wformula;
	vector<string> witem;
	vector<string> witemlabel;
	string emptystring;
	size_t wsize = 0;

	vector<string> queries;
	string query;

	string queryheader;
	string queryfooter;

	bool usepost = true;

	// SELECT DISTINCT ?formula ?item ?itemLabel WHERE {
	//  VALUES ?formula { "x" }
	//  ?item wdt:P274 ?formula.
	//  SERVICE wikibase:label { bd:serviceParam wikibase:language "en". }
	// }
	// ORDER BY ?formula ?item

	//queryheader = "https://query.wikidata.org/sparql?query=SELECT%20DISTINCT%20%3Fformula%20%3Fitem%20%3FitemLabel%20WHERE%20%7B%0AVALUES%20%3Fformula%20%7B";
	queryheader = "https://query-main.wikidata.org/sparql?query=SELECT%20DISTINCT%20%3Fformula%20%3Fitem%20%3FitemLabel%20WHERE%20%7B%0AVALUES%20%3Fformula%20%7B";
	queryfooter = "%20%7D%0A%3Fitem%20wdt%3AP274%20%3Fformula.%0ASERVICE%20wikibase%3Alabel%20%7B%20bd%3AserviceParam%20wikibase%3Alanguage%20%22en%22.%20%7D%0A%7D%0AORDER%20BY%20%3Fformula%20%3Fitem";

	query = queryheader;
	for (size_t i = 0; i < xformulas.size(); i++) {
		if (usepost) {
			if ((i > 0) && (i % 100 == 0)) {
				query += queryfooter;
				queries.push_back(query);
				query = queryheader;
			}
		}
		else {
			if ((i > 0) && (i % 10 == 0)) {
				query += queryfooter;
				queries.push_back(query);
				query = queryheader;
			}
		}

		query += "%20%22";
		query += removeOnesFromFormula(xformulas[i], "%E2%82%8");
		query += "%22";
	}

	query += queryfooter;
	queries.push_back(query);

	vector<string> xmlresults;
	string xmlresult;

	QProgressDialog* progress;
	cEventFilter filter;

	progress = new QProgressDialog("Searching...", "Cancel", 0, (int)queries.size(), this);
	progress->setMinimumWidth(250);
	progress->installEventFilter(&filter);
	progress->setMinimumDuration(0);
	progress->setWindowModality(Qt::ApplicationModal);
	progress->setValue(0);

	for (size_t i = 0; i < queries.size(); i++) {
		progress->setValue((int)i);

		QNetworkAccessManager networkmanager;
		QNetworkRequest request;
		QNetworkReply* response;

		if (usepost) {
			QString body = queries[i].substr(queries[i].find('?') + 1).c_str();
			request.setHeader(QNetworkRequest::ContentTypeHeader, "application/x-www-form-urlencoded");
			//request.setUrl(QUrl("https://query.wikidata.org/sparql"));
			request.setUrl(QUrl("https://query-main.wikidata.org/sparql"));
			response = networkmanager.post(request, body.toUtf8());
		}
		else {
			request.setUrl(QUrl(queries[i].c_str()));
			response = networkmanager.get(request);
		}

		QEventLoop loop;
		QObject::connect(response, SIGNAL(finished()), &loop, SLOT(quit()));
		loop.exec();

		xmlresult = response->readAll().toStdString();
		//cout << xmlresult << endl;

		xmlresults.push_back(xmlresult);

		response->deleteLater();

		if (progress->wasCanceled()) {
			break;
		}
	}

	if (progress->wasCanceled()) {
		delete progress;
		return;
	}

	for (size_t i = 0; i < xmlresults.size(); i++) {

		XercesDOMParser* parser = new XercesDOMParser();

		MemBufInputSource* membuf = new MemBufInputSource((const XMLByte*)xmlresults[i].c_str(), xmlresults[i].length(), "bufid", false);
		parser->parse(*membuf);

		DOMDocument* document = parser->getDocument();

		DOMElement* root = document->getDocumentElement();

		if (!root) {
			return;
		}

		if (compareElementTagName(root, "sparql")) {

			DOMNode* currentNode1 = root->getFirstChild();
			while (currentNode1) {


				if (currentNode1->getNodeType() == DOMNode::ELEMENT_NODE) {

					DOMElement* currentElement1 = dynamic_cast<xercesc::DOMElement*>(currentNode1);
					if (compareElementTagName(currentElement1, "results")) {

						// childrens of results
						DOMNode* currentNode2 = currentNode1->getFirstChild();
						while (currentNode2) {


							if (currentNode2->getNodeType() == DOMNode::ELEMENT_NODE) {

								DOMElement* currentElement2 = dynamic_cast<xercesc::DOMElement*>(currentNode2);
								if (compareElementTagName(currentElement2, "result")) {

									wformula.push_back(emptystring);
									witem.push_back(emptystring);
									witemlabel.push_back(emptystring);
									wsize++;

									// childrens of result
									DOMNode* currentNode3 = currentNode2->getFirstChild();
									while (currentNode3) {


										if (currentNode3->getNodeType() == DOMNode::ELEMENT_NODE) {

											DOMElement* currentElement3 = dynamic_cast<xercesc::DOMElement*>(currentNode3);
											if (compareElementTagName(currentElement3, "binding")) {

												string name = getAttribute(currentElement3, "name");

												if (name.compare("formula") == 0) {


													// childrens of binding
													DOMNode* currentNode4 = currentNode3->getFirstChild();
													while (currentNode4) {


														if (currentNode4->getNodeType() == DOMNode::ELEMENT_NODE) {

															DOMElement* currentElement4 = dynamic_cast<xercesc::DOMElement*>(currentNode4);
															if (compareElementTagName(currentElement4, "literal")) {

																char* temp = XMLString::transcode(currentElement4->getTextContent());
																string formula(temp);
																XMLString::release(&temp);

																wformula[wsize - 1] = formula;
																//cout << formula << " " << i << endl;

															}

														}


														currentNode4 = currentNode4->getNextSibling();

													}

												}

												if (name.compare("item") == 0) {


													// childrens of binding
													DOMNode* currentNode4 = currentNode3->getFirstChild();
													while (currentNode4) {


														if (currentNode4->getNodeType() == DOMNode::ELEMENT_NODE) {

															DOMElement* currentElement4 = dynamic_cast<xercesc::DOMElement*>(currentNode4);
															if (compareElementTagName(currentElement4, "uri")) {

																char* temp = XMLString::transcode(currentElement4->getTextContent());
																string item(temp);
																XMLString::release(&temp);

																witem[wsize - 1] = item;
																//cout << item << " " << i << endl;

															}

														}


														currentNode4 = currentNode4->getNextSibling();

													}


												}

												if (name.compare("itemLabel") == 0) {


													// childrens of binding
													DOMNode* currentNode4 = currentNode3->getFirstChild();
													while (currentNode4) {


														if (currentNode4->getNodeType() == DOMNode::ELEMENT_NODE) {

															DOMElement* currentElement4 = dynamic_cast<xercesc::DOMElement*>(currentNode4);
															if (compareElementTagName(currentElement4, "literal")) {

																char* temp = XMLString::transcode(currentElement4->getTextContent());
																string itemlabel(temp);
																XMLString::release(&temp);

																witemlabel[wsize - 1] = itemlabel;
																//cout << itemlabel << " " << i << endl;

															}

														}


														currentNode4 = currentNode4->getNextSibling();

													}


												}

											}

										}


										currentNode3 = currentNode3->getNextSibling();

									}


								}

							}


							currentNode2 = currentNode2->getNextSibling();

						}


					}

				}


				currentNode1 = currentNode1->getNextSibling();

			}


		}

		delete membuf;
		delete parser;

	}

	progress->setValue((int)queries.size());

	if (progress->wasCanceled()) {
		delete progress;
		return;
	}

	size_t pos;
	for (size_t i = 0; i < witem.size(); i++) {
		pos = witem[i].rfind('/');
		if (pos != string::npos) {
			witem[i] = witem[i].substr(pos + 1);
		}
	}

	for (size_t i = 0; i < wformula.size(); i++) {
		wformula[i] = addOnesToFormula(wformula[i]);
	}

	map<string, int> reducedwformulamap;

	outhtml << "<div>The names of compounds (labels) were searched for each molecular formula:</div><br/><br/>";

	for (size_t i = 0; i < wformula.size(); i++) {
		if (reducedwformulamap.count(wformula[i]) == 0) {
			reducedwformulamap[wformula[i]] = 1;
		}
		else {
			reducedwformulamap[wformula[i]]++;
		}
	}

	for (auto& it : reducedwformulamap) {
		wikiresults[it.first] = it.second;
	}

	for (size_t i = 0; i < wformula.size(); i++) {
		if ((i == 0) || (wformula[i].compare(wformula[i - 1]) != 0)) {
			outhtml << "<br/>" << wformula[i] << ", ";
			if (wikiresults[wformula[i]] == 1) {
				outhtml << wikiresults[wformula[i]] << " item was found:";
			}
			else {
				outhtml << wikiresults[wformula[i]] << " items were found:";
			}
			outhtml << "<br/>";
		}

		outhtml << "<a href=\"https://www.wikidata.org/wiki/" << witem[i] << "\">" << witem[i] << "</a>, " << witemlabel[i];
		outhtml << "<br/>";
	}

	for (int i = 0; i < proxymodel->rowCount(); i++) {
		itemname = peakstablemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, formulacol)));
		wikires = peakstablemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, wikicol)));

		if (itemname && wikires) {
			if (wikiresults.count(itemname->text().toStdString()) == 1) {
				wikires->setData(QVariant::fromValue(wikiresults[itemname->text().toStdString()]), Qt::DisplayRole);
			}
			else {
				wikires->setData("", Qt::DisplayRole);
			}
		}
	}

	wikidatasearchwidget->setHTML(outhtml.str());

	delete progress;

}


void cFormulaPredictor::searchWikidataTaxonsForFormula() {
	ostringstream outhtml;

	int formulacol = 0;
	int mzcol = 1;
	int wikicol = 6;

	set<string> formulas;
	QStandardItem* itemname;
	//QStandardItem* itemmz;
	QStandardItem* wikires;

	//multimap<double, string> invertedmultimap;

	wikiresults.clear();

	string tmpstr;

	for (int i = 0; i < proxymodel->rowCount(); i++) {
		itemname = peakstablemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, formulacol)));
		if (itemname) {
			formulas.insert(itemname->text().toStdString());

			//itemmz = peakstablemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, mzcol)));
			//if (itemmz) {
			//	invertedmultimap.insert(make_pair(itemmz->data(Qt::DisplayRole).toDouble(), itemname->text().toStdString()));
			//}
		}
	}

	if (formulas.size() == 0) {
		return;
	}

	const int limit = 5000;

	if (formulas.size() > limit) {
		QMessageBox msgBox;
		QString errstr = "The maximum number of formulas to be searched is " + QVariant(limit).toString() + ". You generated " + QVariant((int)formulas.size()).toString() + " formulas. ";
		errstr += "Please, optimize the search settings.";
		msgBox.setText(errstr);
		msgBox.exec();
		return;
	}

	vector<string> xformulas;
	for (auto& it : formulas) {
		xformulas.push_back(it);
	}

	vector<string> wformula;
	vector<string> witem;
	vector<string> witemlabel;
	vector<string> wtaxon;
	vector<string> wtaxonname;
	string emptystring;
	size_t wsize = 0;

	vector<string> queries;
	string query;

	string queryheader;
	string queryfooter;

	bool usepost = true;

	// SELECT DISTINCT ?formula ?item ?itemLabel ?taxonName WHERE {
	//  VALUES ?formula { "x" }
	//  ?item wdt:P703 ?taxon; wdt:P274 ?formula; rdfs:label ?itemLabel.
	//	FILTER(LANG(?itemLabel) = "en")				
	//  ?taxon wdt:P225 ?taxonName.
	// }
	// ORDER BY ?formula ?item

	//SELECT DISTINCT ?formula ?item ?itemLabel ?taxon ?taxonName WHERE {
	//  VALUES ?formula { "x" }
	//  ?item wdt:P274 ?formula .
	//  OPTIONAL {
	//	?item wdt:P703 ?taxon .
	//	?taxon wdt:P225 ?taxonName .
	//  }
	//  SERVICE wikibase:label {
	//	bd:serviceParam wikibase:language "en" .
	//  } 
	//}
	//ORDER BY ?formula ?item ?taxon

	//queryheader = "https://query.wikidata.org/sparql?query=SELECT%20DISTINCT%20%3Fformula%20%3Fitem%20%3FitemLabel%20%3FtaxonName%20WHERE%20%7B%0A%20VALUES%20%3Fformula%20%7B";
	
	//queryheader = "https://query-main.wikidata.org/sparql?query=SELECT%20DISTINCT%20%3Fformula%20%3Fitem%20%3FitemLabel%20%3FtaxonName%20WHERE%20%7B%0A%20VALUES%20%3Fformula%20%7B";
	//queryfooter = "%20%7D%0A%20%3Fitem%20wdt%3AP703%20%3Ftaxon%3B%20wdt%3AP274%20%3Fformula%3B%20rdfs%3Alabel%20%3FitemLabel.%0A%20FILTER(LANG(%3FitemLabel)%20%3D%20%22en%22)%09%09%09%09%0A%20%3Ftaxon%20wdt%3AP225%20%3FtaxonName.%0A%7D%0AORDER%20BY%20%3Fformula%20%3Fitem";

	queryheader = "https://query-main.wikidata.org/sparql?query=SELECT%20DISTINCT%20%3Fformula%20%3Fitem%20%3FitemLabel%20%3Ftaxon%20%3FtaxonName%20WHERE%20%7B%0A%20%20VALUES%20%3Fformula%20%7B";
	queryfooter = "%20%7D%0A%20%20%3Fitem%20wdt%3AP274%20%3Fformula%20.%0A%20%20OPTIONAL%20%7B%0A%20%20%20%20%3Fitem%20wdt%3AP703%20%3Ftaxon%20.%0A%20%20%20%20%3Ftaxon%20wdt%3AP225%20%3FtaxonName%20.%0A%20%20%7D%0A%20%20SERVICE%20wikibase%3Alabel%20%7B%0A%20%20%20%20bd%3AserviceParam%20wikibase%3Alanguage%20%22en%22%20.%0A%20%20%7D%20%0A%7D%0AORDER%20BY%20%3Fformula%20%3Fitem%20%3Ftaxon";

	query = queryheader;
	for (size_t i = 0; i < xformulas.size(); i++) {
		if (usepost) {
			if ((i > 0) && (i % 100 == 0)) {
				query += queryfooter;
				queries.push_back(query);
				query = queryheader;
			}
		}
		else {
			if ((i > 0) && (i % 10 == 0)) {
				query += queryfooter;
				queries.push_back(query);
				query = queryheader;
			}
		}

		query += "%20%22";
		query += removeOnesFromFormula(xformulas[i], "%E2%82%8");
		query += "%22";
	}

	query += queryfooter;
	queries.push_back(query);

	vector<string> xmlresults;
	string xmlresult;

	QProgressDialog* progress;
	cEventFilter filter;

	progress = new QProgressDialog("Searching...", "Cancel", 0, (int)queries.size(), this);
	progress->setMinimumWidth(250);
	progress->installEventFilter(&filter);
	progress->setMinimumDuration(0);
	progress->setWindowModality(Qt::ApplicationModal);
	progress->setValue(0);

	for (size_t i = 0; i < queries.size(); i++) {
		progress->setValue((int)i);

		QNetworkAccessManager networkmanager;
		QNetworkRequest request;
		QNetworkReply* response;

		if (usepost) {
			QString body = queries[i].substr(queries[i].find('?') + 1).c_str();
			request.setHeader(QNetworkRequest::ContentTypeHeader, "application/x-www-form-urlencoded");
			//request.setUrl(QUrl("https://query.wikidata.org/sparql"));
			request.setUrl(QUrl("https://query-main.wikidata.org/sparql"));
			response = networkmanager.post(request, body.toUtf8());
		}
		else {
			request.setUrl(QUrl(queries[i].c_str()));
			response = networkmanager.get(request);
		}

		QEventLoop loop;
		QObject::connect(response, SIGNAL(finished()), &loop, SLOT(quit()));
		loop.exec();

		xmlresult = response->readAll().toStdString();
		//cout << xmlresult << endl;

		xmlresults.push_back(xmlresult);

		response->deleteLater();

		if (progress->wasCanceled()) {
			break;
		}
	}

	if (progress->wasCanceled()) {
		delete progress;
		return;
	}

	for (size_t i = 0; i < xmlresults.size(); i++) {

		XercesDOMParser* parser = new XercesDOMParser();

		MemBufInputSource* membuf = new MemBufInputSource((const XMLByte*)xmlresults[i].c_str(), xmlresults[i].length(), "bufid", false);
		parser->parse(*membuf);

		DOMDocument* document = parser->getDocument();

		DOMElement* root = document->getDocumentElement();

		if (!root) {
			return;
		}

		if (compareElementTagName(root, "sparql")) {

			DOMNode* currentNode1 = root->getFirstChild();
			while (currentNode1) {


				if (currentNode1->getNodeType() == DOMNode::ELEMENT_NODE) {

					DOMElement* currentElement1 = dynamic_cast<xercesc::DOMElement*>(currentNode1);
					if (compareElementTagName(currentElement1, "results")) {

						// childrens of results
						DOMNode* currentNode2 = currentNode1->getFirstChild();
						while (currentNode2) {


							if (currentNode2->getNodeType() == DOMNode::ELEMENT_NODE) {

								DOMElement* currentElement2 = dynamic_cast<xercesc::DOMElement*>(currentNode2);
								if (compareElementTagName(currentElement2, "result")) {

									wformula.push_back(emptystring);
									witem.push_back(emptystring);
									witemlabel.push_back(emptystring);
									wtaxon.push_back(emptystring);
									wtaxonname.push_back(emptystring);
									wsize++;

									// childrens of result
									DOMNode* currentNode3 = currentNode2->getFirstChild();
									while (currentNode3) {


										if (currentNode3->getNodeType() == DOMNode::ELEMENT_NODE) {

											DOMElement* currentElement3 = dynamic_cast<xercesc::DOMElement*>(currentNode3);
											if (compareElementTagName(currentElement3, "binding")) {

												string name = getAttribute(currentElement3, "name");

												if (name.compare("formula") == 0) {


													// childrens of binding
													DOMNode* currentNode4 = currentNode3->getFirstChild();
													while (currentNode4) {


														if (currentNode4->getNodeType() == DOMNode::ELEMENT_NODE) {

															DOMElement* currentElement4 = dynamic_cast<xercesc::DOMElement*>(currentNode4);
															if (compareElementTagName(currentElement4, "literal")) {

																char* temp = XMLString::transcode(currentElement4->getTextContent());
																string formula(temp);
																XMLString::release(&temp);

																wformula[wsize - 1] = formula;
																//cout << formula << " " << i << endl;

															}

														}


														currentNode4 = currentNode4->getNextSibling();

													}

												}

												if (name.compare("item") == 0) {


													// childrens of binding
													DOMNode* currentNode4 = currentNode3->getFirstChild();
													while (currentNode4) {


														if (currentNode4->getNodeType() == DOMNode::ELEMENT_NODE) {

															DOMElement* currentElement4 = dynamic_cast<xercesc::DOMElement*>(currentNode4);
															if (compareElementTagName(currentElement4, "uri")) {

																char* temp = XMLString::transcode(currentElement4->getTextContent());
																string item(temp);
																XMLString::release(&temp);

																witem[wsize - 1] = item;
																//cout << item << " " << i << endl;

															}

														}


														currentNode4 = currentNode4->getNextSibling();

													}


												}

												if (name.compare("itemLabel") == 0) {


													// childrens of binding
													DOMNode* currentNode4 = currentNode3->getFirstChild();
													while (currentNode4) {


														if (currentNode4->getNodeType() == DOMNode::ELEMENT_NODE) {

															DOMElement* currentElement4 = dynamic_cast<xercesc::DOMElement*>(currentNode4);
															if (compareElementTagName(currentElement4, "literal")) {

																char* temp = XMLString::transcode(currentElement4->getTextContent());
																string itemlabel(temp);
																XMLString::release(&temp);

																witemlabel[wsize - 1] = itemlabel;
																//cout << itemlabel << " " << i << endl;

															}

														}


														currentNode4 = currentNode4->getNextSibling();

													}


												}

												if (name.compare("taxon") == 0) {


													// childrens of binding
													DOMNode* currentNode4 = currentNode3->getFirstChild();
													while (currentNode4) {


														if (currentNode4->getNodeType() == DOMNode::ELEMENT_NODE) {

															DOMElement* currentElement4 = dynamic_cast<xercesc::DOMElement*>(currentNode4);
															if (compareElementTagName(currentElement4, "uri")) {

																char* temp = XMLString::transcode(currentElement4->getTextContent());
																string taxon(temp);
																XMLString::release(&temp);

																wtaxon[wsize - 1] = taxon;
																//cout << taxon << " " << i << endl;

															}

														}


														currentNode4 = currentNode4->getNextSibling();

													}


												}

												if (name.compare("taxonName") == 0) {


													// childrens of binding
													DOMNode* currentNode4 = currentNode3->getFirstChild();
													while (currentNode4) {


														if (currentNode4->getNodeType() == DOMNode::ELEMENT_NODE) {

															DOMElement* currentElement4 = dynamic_cast<xercesc::DOMElement*>(currentNode4);
															if (compareElementTagName(currentElement4, "literal")) {

																char* temp = XMLString::transcode(currentElement4->getTextContent());
																string taxonname(temp);
																XMLString::release(&temp);

																wtaxonname[wsize - 1] = taxonname;
																//cout << taxonname << " " << i << endl;

															}

														}


														currentNode4 = currentNode4->getNextSibling();

													}


												}

											}

										}


										currentNode3 = currentNode3->getNextSibling();

									}


								}

							}


							currentNode2 = currentNode2->getNextSibling();

						}


					}

				}


				currentNode1 = currentNode1->getNextSibling();

			}


		}

		delete membuf;
		delete parser;

	}

	progress->setValue((int)queries.size());

	if (progress->wasCanceled()) {
		delete progress;
		return;
	}

	size_t pos;
	for (size_t i = 0; i < witem.size(); i++) {
		pos = witem[i].rfind('/');
		if (pos != string::npos) {
			witem[i] = witem[i].substr(pos + 1);
		}
	}

	for (size_t i = 0; i < wtaxon.size(); i++) {
		pos = wtaxon[i].rfind('/');
		if (pos != string::npos) {
			wtaxon[i] = wtaxon[i].substr(pos + 1);
		}
	}

	for (size_t i = 0; i < wformula.size(); i++) {
		wformula[i] = addOnesToFormula(wformula[i]);
	}

	vector<string> reducedwformula;
	vector<string> reducedwitem;
	vector<string> reducedwitemlabel;
	vector< vector<string> > reducedwtaxon;
	vector< vector<string> > reducedwtaxonname;
	map<string, set<string> > formulataxon;

	for (int i = 0; i < witem.size(); i++) {

		if (!wtaxon[i].empty() && !wtaxonname[i].empty()) {

			if ((reducedwformula.size() > 0) && (reducedwitem.size() > 0) && (reducedwformula.back().compare(wformula[i]) == 0) && (reducedwitem.back().compare(witem[i]) == 0)) {
				reducedwtaxon.back().push_back(wtaxon[i]);
				reducedwtaxonname.back().push_back(wtaxonname[i]);
			}
			else {
				reducedwformula.push_back(wformula[i]);
				reducedwitem.push_back(witem[i]);
				reducedwitemlabel.push_back(witemlabel[i]);

				vector<string> strvec1;
				reducedwtaxon.push_back(strvec1);
				reducedwtaxon.back().push_back(wtaxon[i]);

				vector<string> strvec2;
				reducedwtaxonname.push_back(strvec2);
				reducedwtaxonname.back().push_back(wtaxonname[i]);
			}

			formulataxon[wformula[i]].insert(wtaxonname[i]);

		}
		else {

			wikiresults[wformula[i]] = 0;

		}

	}

	for (auto& it : formulataxon) {
		wikiresults[it.first] = (int)it.second.size();
	}

	//for (auto& it : wformula) {
	//	if (parameters->wikidataresults.count(it) == 0) {
	//		parameters->wikidataresults[it] = 0;
	//	}
	//}

	outhtml << "<div>The statements \"found in taxon\" were searched for each molecular formula:</div><br/><br/>";

	int kwritten = 0;
	for (size_t i = 0; i < reducedwitem.size(); i++) {
		outhtml << "<div>" << reducedwformula[i] << ", <a href=\"https://www.wikidata.org/wiki/" << reducedwitem[i] << "\">" << reducedwitem[i] << "</a>";
		outhtml << ", " << reducedwitemlabel[i];
		outhtml << "<br/>";
		if (reducedwtaxon[i].size() != 1) {
			outhtml << reducedwtaxon[i].size() << " taxa found: <br/>";
		}
		else {
			outhtml << reducedwtaxon[i].size() << " taxon found: <br/>";
		}
		kwritten = 0;
		for (size_t j = 0; j < reducedwtaxonname[i].size(); j++) {
			if (reducedwtaxonname[i][j].size() > 0) {
				if (kwritten > 0) {
					outhtml << "<br/>";
				}
				outhtml << "<a href=\"https://www.wikidata.org/wiki/" << reducedwtaxon[i][j] << "\">" << reducedwtaxon[i][j] << "</a>, " << reducedwtaxonname[i][j];
				kwritten++;
			}
		}
		if (kwritten == 0) {
			outhtml << "-";
		}
		outhtml << "</div><br/>";
	}

	for (int i = 0; i < proxymodel->rowCount(); i++) {
		itemname = peakstablemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, formulacol)));
		wikires = peakstablemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, wikicol)));

		if (itemname && wikires) {
			if (wikiresults.count(itemname->text().toStdString()) == 1) {
				wikires->setData(QVariant::fromValue(wikiresults[itemname->text().toStdString()]), Qt::DisplayRole);
			}
			else {
				wikires->setData("", Qt::DisplayRole);
			}
		}
	}

	wikidatasearchwidget->setHTML(outhtml.str());

	delete progress;

}


void cFormulaPredictor::searchWikidataUseRoleForFormula() {
	ostringstream outhtml;

	int formulacol = 0;
	int mzcol = 1;
	int wikicol = 6;

	set<string> formulas;
	QStandardItem* itemname;
	//QStandardItem* itemmz;
	QStandardItem* wikires;

	//multimap<double, string> invertedmultimap;

	wikiresults.clear();

	string tmpstr;

	for (int i = 0; i < proxymodel->rowCount(); i++) {
		itemname = peakstablemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, formulacol)));
		if (itemname) {
			formulas.insert(itemname->text().toStdString());

			//itemmz = peakstablemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, mzcol)));
			//if (itemmz) {
			//	invertedmultimap.insert(make_pair(itemmz->data(Qt::DisplayRole).toDouble(), itemname->text().toStdString()));
			//}
		}
	}

	if (formulas.size() == 0) {
		return;
	}

	const int limit = 5000;

	if (formulas.size() > limit) {
		QMessageBox msgBox;
		QString errstr = "The maximum number of formulas to be searched is " + QVariant(limit).toString() + ". You generated " + QVariant((int)formulas.size()).toString() + " formulas. ";
		errstr += "Please, optimize the search settings.";
		msgBox.setText(errstr);
		msgBox.exec();
		return;
	}

	vector<string> xformulas;
	for (auto& it : formulas) {
		xformulas.push_back(it);
	}

	vector<string> wformula;
	vector<string> witem;
	vector<string> witemlabel;
	vector<string> wrole;
	vector<string> wrolelabel;
	string emptystring;
	size_t wsize = 0;

	vector<string> queries;
	string query;

	string queryheader;
	string queryfooter;

	bool usepost = true;

	// SELECT DISTINCT ?formula ?item ?itemLabel ?role ?roleLabel WHERE {
	//  VALUES ?formula { "x" }
	//  ?item (wdt:P366|wdt:P2868) ?role; wdt:P274 ?formula.
	//  SERVICE wikibase:label { bd:serviceParam wikibase:language "en". }
	// }
	// ORDER BY ?formula ?item

	//SELECT DISTINCT ?formula ?item ?itemLabel ?role ?roleLabel WHERE {
	//  VALUES ?formula { "x" }
	//  ?item wdt:P274 ?formula .
	//  OPTIONAL {
	//	?item (wdt:P366|wdt:P2868) ?role . 
	//  }
	//  SERVICE wikibase:label { bd:serviceParam wikibase:language "en" . }
	//}
	//ORDER BY ?formula ?item ?role

	//queryheader = "https://query.wikidata.org/sparql?query=SELECT%20DISTINCT%20%3Fformula%20%3Fitem%20%3FitemLabel%20%3Frole%20%3FroleLabel%20WHERE%20%7B%0A%20%20VALUES%20%3Fformula%20%7B";
	
	//queryheader = "https://query-main.wikidata.org/sparql?query=SELECT%20DISTINCT%20%3Fformula%20%3Fitem%20%3FitemLabel%20%3Frole%20%3FroleLabel%20WHERE%20%7B%0A%20%20VALUES%20%3Fformula%20%7B";
	//queryfooter = "%20%7D%0A%20%20%3Fitem%20(wdt%3AP366%7Cwdt%3AP2868)%20%3Frole%3B%20wdt%3AP274%20%3Fformula.%0A%20%20SERVICE%20wikibase%3Alabel%20%7B%20bd%3AserviceParam%20wikibase%3Alanguage%20%22en%22.%20%7D%0A%7D%0AORDER%20BY%20%3Fformula%20%3Fitem";

	queryheader = "https://query-main.wikidata.org/sparql?query=SELECT%20DISTINCT%20%3Fformula%20%3Fitem%20%3FitemLabel%20%3Frole%20%3FroleLabel%20WHERE%20%7B%0A%20%20VALUES%20%3Fformula%20%7B";
	queryfooter = "%20%7D%0A%20%20%3Fitem%20wdt%3AP274%20%3Fformula%20.%0A%20%20OPTIONAL%20%7B%0A%20%20%20%20%3Fitem%20(wdt%3AP366%7Cwdt%3AP2868)%20%3Frole%20.%20%0A%20%20%7D%0A%20%20SERVICE%20wikibase%3Alabel%20%7B%20bd%3AserviceParam%20wikibase%3Alanguage%20%22en%22%20.%20%7D%0A%7D%0AORDER%20BY%20%3Fformula%20%3Fitem%20%3Frole";

	query = queryheader;
	for (size_t i = 0; i < xformulas.size(); i++) {
		if (usepost) {
			if ((i > 0) && (i % 100 == 0)) {
				query += queryfooter;
				queries.push_back(query);
				query = queryheader;
			}
		}
		else {
			if ((i > 0) && (i % 10 == 0)) {
				query += queryfooter;
				queries.push_back(query);
				query = queryheader;
			}
		}

		query += "%20%22";
		query += removeOnesFromFormula(xformulas[i], "%E2%82%8");
		query += "%22";
	}

	query += queryfooter;
	queries.push_back(query);

	vector<string> xmlresults;
	string xmlresult;

	QProgressDialog* progress;
	cEventFilter filter;

	progress = new QProgressDialog("Searching...", "Cancel", 0, (int)queries.size(), this);
	progress->setMinimumWidth(250);
	progress->installEventFilter(&filter);
	progress->setMinimumDuration(0);
	progress->setWindowModality(Qt::ApplicationModal);
	progress->setValue(0);

	for (size_t i = 0; i < queries.size(); i++) {
		progress->setValue((int)i);

		QNetworkAccessManager networkmanager;
		QNetworkRequest request;
		QNetworkReply* response;

		if (usepost) {
			QString body = queries[i].substr(queries[i].find('?') + 1).c_str();
			request.setHeader(QNetworkRequest::ContentTypeHeader, "application/x-www-form-urlencoded");
			//request.setUrl(QUrl("https://query.wikidata.org/sparql"));
			request.setUrl(QUrl("https://query-main.wikidata.org/sparql"));
			response = networkmanager.post(request, body.toUtf8());
		}
		else {
			request.setUrl(QUrl(queries[i].c_str()));
			response = networkmanager.get(request);
		}

		QEventLoop loop;
		QObject::connect(response, SIGNAL(finished()), &loop, SLOT(quit()));
		loop.exec();

		xmlresult = response->readAll().toStdString();
		//cout << xmlresult << endl;

		xmlresults.push_back(xmlresult);

		response->deleteLater();

		if (progress->wasCanceled()) {
			break;
		}
	}

	if (progress->wasCanceled()) {
		delete progress;
		return;
	}

	for (size_t i = 0; i < xmlresults.size(); i++) {

		XercesDOMParser* parser = new XercesDOMParser();

		MemBufInputSource* membuf = new MemBufInputSource((const XMLByte*)xmlresults[i].c_str(), xmlresults[i].length(), "bufid", false);
		parser->parse(*membuf);

		DOMDocument* document = parser->getDocument();

		DOMElement* root = document->getDocumentElement();

		if (!root) {
			return;
		}

		if (compareElementTagName(root, "sparql")) {

			DOMNode* currentNode1 = root->getFirstChild();
			while (currentNode1) {


				if (currentNode1->getNodeType() == DOMNode::ELEMENT_NODE) {

					DOMElement* currentElement1 = dynamic_cast<xercesc::DOMElement*>(currentNode1);
					if (compareElementTagName(currentElement1, "results")) {

						// childrens of results
						DOMNode* currentNode2 = currentNode1->getFirstChild();
						while (currentNode2) {


							if (currentNode2->getNodeType() == DOMNode::ELEMENT_NODE) {

								DOMElement* currentElement2 = dynamic_cast<xercesc::DOMElement*>(currentNode2);
								if (compareElementTagName(currentElement2, "result")) {

									wformula.push_back(emptystring);
									witem.push_back(emptystring);
									witemlabel.push_back(emptystring);
									wrole.push_back(emptystring);
									wrolelabel.push_back(emptystring);
									wsize++;

									// childrens of result
									DOMNode* currentNode3 = currentNode2->getFirstChild();
									while (currentNode3) {


										if (currentNode3->getNodeType() == DOMNode::ELEMENT_NODE) {

											DOMElement* currentElement3 = dynamic_cast<xercesc::DOMElement*>(currentNode3);
											if (compareElementTagName(currentElement3, "binding")) {

												string name = getAttribute(currentElement3, "name");

												if (name.compare("formula") == 0) {


													// childrens of binding
													DOMNode* currentNode4 = currentNode3->getFirstChild();
													while (currentNode4) {


														if (currentNode4->getNodeType() == DOMNode::ELEMENT_NODE) {

															DOMElement* currentElement4 = dynamic_cast<xercesc::DOMElement*>(currentNode4);
															if (compareElementTagName(currentElement4, "literal")) {

																char* temp = XMLString::transcode(currentElement4->getTextContent());
																string formula(temp);
																XMLString::release(&temp);

																wformula[wsize - 1] = formula;
																//cout << formula << " " << i << endl;

															}

														}


														currentNode4 = currentNode4->getNextSibling();

													}

												}

												if (name.compare("item") == 0) {


													// childrens of binding
													DOMNode* currentNode4 = currentNode3->getFirstChild();
													while (currentNode4) {


														if (currentNode4->getNodeType() == DOMNode::ELEMENT_NODE) {

															DOMElement* currentElement4 = dynamic_cast<xercesc::DOMElement*>(currentNode4);
															if (compareElementTagName(currentElement4, "uri")) {

																char* temp = XMLString::transcode(currentElement4->getTextContent());
																string item(temp);
																XMLString::release(&temp);

																witem[wsize - 1] = item;
																//cout << item << " " << i << endl;

															}

														}


														currentNode4 = currentNode4->getNextSibling();

													}


												}

												if (name.compare("itemLabel") == 0) {


													// childrens of binding
													DOMNode* currentNode4 = currentNode3->getFirstChild();
													while (currentNode4) {


														if (currentNode4->getNodeType() == DOMNode::ELEMENT_NODE) {

															DOMElement* currentElement4 = dynamic_cast<xercesc::DOMElement*>(currentNode4);
															if (compareElementTagName(currentElement4, "literal")) {

																char* temp = XMLString::transcode(currentElement4->getTextContent());
																string itemlabel(temp);
																XMLString::release(&temp);

																witemlabel[wsize - 1] = itemlabel;
																//cout << itemlabel << " " << i << endl;

															}

														}


														currentNode4 = currentNode4->getNextSibling();

													}


												}

												if (name.compare("role") == 0) {


													// childrens of binding
													DOMNode* currentNode4 = currentNode3->getFirstChild();
													while (currentNode4) {


														if (currentNode4->getNodeType() == DOMNode::ELEMENT_NODE) {

															DOMElement* currentElement4 = dynamic_cast<xercesc::DOMElement*>(currentNode4);
															if (compareElementTagName(currentElement4, "uri")) {

																char* temp = XMLString::transcode(currentElement4->getTextContent());
																string role(temp);
																XMLString::release(&temp);

																wrole[wsize - 1] = role;
																//cout << role << " " << i << endl;

															}

														}


														currentNode4 = currentNode4->getNextSibling();

													}


												}

												if (name.compare("roleLabel") == 0) {


													// childrens of binding
													DOMNode* currentNode4 = currentNode3->getFirstChild();
													while (currentNode4) {


														if (currentNode4->getNodeType() == DOMNode::ELEMENT_NODE) {

															DOMElement* currentElement4 = dynamic_cast<xercesc::DOMElement*>(currentNode4);
															if (compareElementTagName(currentElement4, "literal")) {

																char* temp = XMLString::transcode(currentElement4->getTextContent());
																string rolelabel(temp);
																XMLString::release(&temp);

																wrolelabel[wsize - 1] = rolelabel;
																//cout << rolelabel << " " << i << endl;

															}

														}


														currentNode4 = currentNode4->getNextSibling();

													}


												}

											}

										}


										currentNode3 = currentNode3->getNextSibling();

									}


								}

							}


							currentNode2 = currentNode2->getNextSibling();

						}


					}

				}


				currentNode1 = currentNode1->getNextSibling();

			}


		}

		delete membuf;
		delete parser;

	}

	progress->setValue((int)queries.size());

	if (progress->wasCanceled()) {
		delete progress;
		return;
	}

	size_t pos;
	for (size_t i = 0; i < witem.size(); i++) {
		pos = witem[i].rfind('/');
		if (pos != string::npos) {
			witem[i] = witem[i].substr(pos + 1);
		}
	}

	for (size_t i = 0; i < wrole.size(); i++) {
		pos = wrole[i].rfind('/');
		if (pos != string::npos) {
			wrole[i] = wrole[i].substr(pos + 1);
		}
	}

	for (size_t i = 0; i < wformula.size(); i++) {
		wformula[i] = addOnesToFormula(wformula[i]);
	}

	vector<string> reducedwformula;
	vector<string> reducedwitem;
	vector<string> reducedwitemlabel;
	vector< vector<string> > reducedwrole;
	vector< vector<string> > reducedwrolelabel;
	map<string, set<string> > formularolelabel;

	for (int i = 0; i < witem.size(); i++) {

		if (!wrole[i].empty() && !wrolelabel[i].empty()) {

			if ((reducedwformula.size() > 0) && (reducedwitem.size() > 0) && (reducedwformula.back().compare(wformula[i]) == 0) && (reducedwitem.back().compare(witem[i]) == 0)) {
				reducedwrole.back().push_back(wrole[i]);
				reducedwrolelabel.back().push_back(wrolelabel[i]);
			}
			else {
				reducedwformula.push_back(wformula[i]);
				reducedwitem.push_back(witem[i]);
				reducedwitemlabel.push_back(witemlabel[i]);

				vector<string> strvec1;
				reducedwrole.push_back(strvec1);
				reducedwrole.back().push_back(wrole[i]);

				vector<string> strvec2;
				reducedwrolelabel.push_back(strvec2);
				reducedwrolelabel.back().push_back(wrolelabel[i]);
			}

			formularolelabel[wformula[i]].insert(wrolelabel[i]);

		}
		else {

			wikiresults[wformula[i]] = 0;

		}

	}

	for (auto& it : formularolelabel) {
		wikiresults[it.first] = (int)it.second.size();
	}

	outhtml << "<div>The statements \"has use\" or \"subject has role\" of use were searched for each molecular formula:</div><br/><br/>";

	int kwritten = 0;
	for (size_t i = 0; i < reducedwitem.size(); i++) {
		outhtml << "<div>" << reducedwformula[i] << ", <a href=\"https://www.wikidata.org/wiki/" << reducedwitem[i] << "\">" << reducedwitem[i] << "</a>";
		outhtml << ", " << reducedwitemlabel[i];
		outhtml << "<br/>";
		if (reducedwrole[i].size() != 1) {
			outhtml << reducedwrole[i].size() << " items were found: <br/>";
		}
		else {
			outhtml << reducedwrole[i].size() << " item was found: <br/>";
		}
		kwritten = 0;
		for (size_t j = 0; j < reducedwrolelabel[i].size(); j++) {
			if (reducedwrolelabel[i][j].size() > 0) {
				if (kwritten > 0) {
					outhtml << "<br/>";
				}
				outhtml << "<a href=\"https://www.wikidata.org/wiki/" << reducedwrole[i][j] << "\">" << reducedwrole[i][j] << "</a>, " << reducedwrolelabel[i][j];
				kwritten++;
			}
		}
		if (kwritten == 0) {
			outhtml << "-";
		}
		outhtml << "</div><br/>";
	}

	for (int i = 0; i < proxymodel->rowCount(); i++) {
		itemname = peakstablemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, formulacol)));
		wikires = peakstablemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, wikicol)));

		if (itemname && wikires) {
			if (wikiresults.count(itemname->text().toStdString()) == 1) {
				wikires->setData(QVariant::fromValue(wikiresults[itemname->text().toStdString()]), Qt::DisplayRole);
			}
			else {
				wikires->setData("", Qt::DisplayRole);
			}
		}
	}

	wikidatasearchwidget->setHTML(outhtml.str());

	delete progress;

}


void cFormulaPredictor::searchWikidata() {
	bool repeatsearch = false;
	if (!wikidatasearchwidget->getHTML().empty()) {
		QMessageBox::StandardButton reply;
		reply = QMessageBox::question(this, "Search Wikidata...", "Search again ?", QMessageBox::Yes | QMessageBox::No);

		if (reply == QMessageBox::Yes) {
			repeatsearch = true;
		}
	}

	if (repeatsearch || wikidatasearchwidget->getHTML().empty()) {

		const QStringList items{ 
			tr("Names"), 
			tr("Taxa"), 
			tr("Has use/role"), 
			tr("Keywords in Metadata") 
		};

		bool ok;
		QString item = QInputDialog::getItem(this, tr("Search Wikidata..."), tr("Search for:"), items, lastwikioption, false, &ok);
		if (ok && !item.isEmpty()) {

			if (item.toStdString().compare(items[0].toStdString()) == 0) {
				lastwikioption = 0;
				searchWikidataNamesForFormula();
			}

			if (item.toStdString().compare(items[1].toStdString()) == 0) {
				lastwikioption = 1;
				searchWikidataTaxonsForFormula();
			}

			if (item.toStdString().compare(items[2].toStdString()) == 0) {
				lastwikioption = 2;
				searchWikidataUseRoleForFormula();
			}

			if (item.toStdString().compare(items[3].toStdString()) == 0) {
				lastwikioption = 3;
				searchWikidataKeywordsForFormula();
			}

		}

	}

	wikidatasearchwidget->show();
	wikidatasearchwidget->activateWindow();
	if (wikidatasearchwidget->isMinimized()) {
		wikidatasearchwidget->showNormal();
	}
}


void cFormulaPredictor::searchAI() {
	bool repeatsearch = false;
	if (!aisearchwidget->getHTML().empty()) {
		QMessageBox::StandardButton reply;
		reply = QMessageBox::question(this, "Search using AI...", "Search again ?", QMessageBox::Yes | QMessageBox::No);

		if (reply == QMessageBox::Yes) {
			repeatsearch = true;
		}
	}

	if (repeatsearch || aisearchwidget->getHTML().empty()) {

		int formulacol = 0;
		int mzcol = 1;
		//int aicol = 7;

		set<string> formulas;
		QStandardItem* itemname;
		//QStandardItem* itemmz;
		//QStandardItem* aires;

		//multimap<double, string> invertedmultimap;

		airesults.clear();

		string tmpstr;

		for (int i = 0; i < proxymodel->rowCount(); i++) {
			itemname = peakstablemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, formulacol)));
			if (itemname) {
				formulas.insert(itemname->text().toStdString());

				//itemmz = peakstablemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, mzcol)));
				//if (itemmz) {
				//	invertedmultimap.insert(make_pair(itemmz->data(Qt::DisplayRole).toDouble(), itemname->text().toStdString()));
				//}
			}
		}

		if (formulas.size() == 0) {
			return;
		}

		const int limit = 1000;

		if (formulas.size() > limit) {
			QMessageBox msgBox;
			QString errstr = "The maximum number of formulas to be searched is " + QVariant(limit).toString() + ". You generated " + QVariant((int)formulas.size()).toString() + " formulas. ";
			errstr += "Please, optimize the search settings.";
			msgBox.setText(errstr);
			msgBox.exec();
			return;
		}

		aisettings->setFormulas(formulas);

		if (aisettings->exec() == QDialog::Accepted) {
			searchAIOnlineForFormula(aisettings->getQueryType(), aisettings->getProvider(), aisettings->getEndpoint(), aisettings->getKey(), aisettings->getModel(), aisettings->getPrompt(), aisettings->getManualResponse());
		}
		else {
			return;
		}

	}

	aisearchwidget->show();
	aisearchwidget->activateWindow();
	if (aisearchwidget->isMinimized()) {
		aisearchwidget->showNormal();
	}
}


void cFormulaPredictor::searchAIOnlineForFormula(int querytype, eProvider provider, string endpoint, string key, string model, string prompt, string manualresponse) {
	ostringstream outhtml;
	
	int formulacol = 0;
	int mzcol = 1;
	//int aicol = 7;

	set<string> formulas;
	QStandardItem* itemname;
	QStandardItem* itemmz;
	//QStandardItem* aires;

	multimap<double, string> invertedmultimap;

	airesults.clear();

	string tmpstr;

	for (int i = 0; i < proxymodel->rowCount(); i++) {
		itemname = peakstablemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, formulacol)));
		if (itemname) {
			formulas.insert(itemname->text().toStdString());

			itemmz = peakstablemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, mzcol)));
			if (itemmz) {
				invertedmultimap.insert(make_pair(itemmz->data(Qt::DisplayRole).toDouble(), itemname->text().toStdString()));
			}
		}
	}

	if (formulas.size() == 0) {
		return;
	}

	const int limit = 1000;

	if (formulas.size() > limit) {
		QMessageBox msgBox;
		QString errstr = "The maximum number of formulas to be searched is " + QVariant(limit).toString() + ". You generated " + QVariant((int)formulas.size()).toString() + " formulas. ";
		errstr += "Please, optimize the search settings.";
		msgBox.setText(errstr);
		msgBox.exec();
		return;
	}

	QUrl url;
	QNetworkAccessManager manager;

	string googleurl;

	if (provider == google) {
		googleurl = endpoint;
		googleurl += "/";
		googleurl += model;
		googleurl += ":generateContent";
		url.setUrl(googleurl.c_str());
	}
	else {
		url.setUrl(endpoint.c_str());
	}

	QNetworkRequest request(url);
	request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

	QJsonObject message;
	QJsonArray messages;
	QJsonObject body;

	QJsonObject text;
	QJsonObject parts;
	QJsonObject contents;

	QJsonDocument doc;

	switch (provider) {
		case openrouter:
			request.setRawHeader("Authorization", QString("Bearer %1").arg(key.c_str()).toUtf8());

			message["role"] = "user";
			message["content"] = prompt.c_str();

			messages.append(message);

			body["model"] = model.c_str();
			body["messages"] = messages;

			doc.setObject(body);
			break;
		case groq:
			request.setRawHeader("Authorization", QString("Bearer %1").arg(key.c_str()).toUtf8());

			message["role"] = "user";
			message["content"] = prompt.c_str();

			messages.append(message);

			body["model"] = model.c_str();
			body["messages"] = messages;

			doc.setObject(body);
			break;
		case google:
			request.setRawHeader("x-goog-api-key", QString("%1").arg(key.c_str()).toUtf8());

			text["text"] = prompt.c_str();
			parts["parts"] = QJsonArray{ text };
			contents["contents"] = QJsonArray{ parts };

			doc.setObject(contents);
			break;
		case openai:
			request.setRawHeader("Authorization", QString("Bearer %1").arg(key.c_str()).toUtf8());

			message["role"] = "user";
			message["content"] = prompt.c_str();

			messages.append(message);

			body["model"] = model.c_str();
			body["messages"] = messages;

			doc.setObject(body);
			break;
		case manual:
			break;
		default:
			break;
	}

	//cout << "Input JSON: " << endl;
	//cout << QJsonDocument(doc).toJson().toStdString() << endl << endl;

	QProgressDialog* progress;
	cEventFilter filter;

	progress = new QProgressDialog("Waiting for model response...", "Cancel", 0, 100, this);
	progress->setMinimumWidth(250);
	progress->installEventFilter(&filter);
	progress->setMinimumDuration(0);
	progress->setWindowModality(Qt::ApplicationModal);
	progress->setValue(10);

	map<string, multimap<string, string> > namesmap;
	string part1;
	string part2;
	string part3;
	//string tmppart;
	size_t pos;

	string line;

	QNetworkReply* response;
	QEventLoop loop;

	if (provider != manual) {
		response = manager.post(request, doc.toJson());

		QObject::connect(response, SIGNAL(finished()), &loop, SLOT(quit()));
		QObject::connect(progress, SIGNAL(canceled()), &loop, SLOT(quit()));
		loop.exec();
	}

	if ((provider == manual) || (response->error() == QNetworkReply::NoError)) {
		QByteArray responseData;
		QJsonDocument jsonResponse;
		QJsonObject obj;
		QJsonArray jsonarray;

		if (provider != manual) {
			responseData = response->readAll();
			jsonResponse = QJsonDocument::fromJson(responseData);
			obj = jsonResponse.object();

			//cout << "OUTPUT JSON: " << endl;
			//cout << QJsonDocument(obj).toJson().toStdString() << endl << endl;
		}

		switch (provider) {
			case openrouter:
				jsonarray = obj["choices"].toArray();
				break;
			case groq:
				jsonarray = obj["choices"].toArray();
				break;
			case google:
				jsonarray = obj["candidates"].toArray();
				break;
			case openai:
				jsonarray = obj["choices"].toArray();
				break;
			case manual:
				break;
			default:
				jsonarray = obj["choices"].toArray();
				break;
		}

		if ((provider == manual) || ((provider != manual) && (!jsonarray.isEmpty()))) {
			string content;

			switch (provider) {
				case openrouter:
					content = jsonarray[0].toObject()["message"].toObject()["content"].toString().toStdString();
					break;
				case groq:
					content = jsonarray[0].toObject()["message"].toObject()["content"].toString().toStdString();
					break;
				case google:
					if (!jsonarray[0].toObject()["content"].toObject()["parts"].toArray().isEmpty()) {
						content = jsonarray[0].toObject()["content"].toObject()["parts"].toArray()[0].toObject()["text"].toString().toStdString();
					}
					break;
				case openai:
					content = jsonarray[0].toObject()["message"].toObject()["content"].toString().toStdString();
					break;
				case manual:
					content = manualresponse;
					break;
				default:
					content = jsonarray[0].toObject()["message"].toObject()["content"].toString().toStdString();
					break;
			}

			outhtml << "<div>Response:</div><br/>";

			istringstream inputstream1(content);

			while (getline(inputstream1, line)) {
				outhtml << "<div>" << line << "</div>" << endl;

				//pos = line.find(';');
				pos = string::npos; /* disabled */
				if (pos != string::npos) {
					part1 = line.substr(0, pos);
					part1 = trimspaces(part1);
					line = line.substr(pos + 1);

					pos = line.find(';');
					if (pos != string::npos) {
						part2 = line.substr(0, pos);
						part2 = trimspaces(part2);
						part3 = line.substr(pos + 1);
						part3 = trimspaces(part3);

						if (/*(part2.find("UNKNOWN") == string::npos) &&*/ (part3.find("UNKNOWN") == string::npos)) {
							namesmap[part1].insert(make_pair(part2, part3));

							//tmppart = part3;

							//pos = tmppart.find(',');
							//while (pos != string::npos) {
							//	namesmap[part1].insert(make_pair(part2, tmppart.substr(0, pos)));
							//	tmppart = tmppart.substr(pos + 1);
							//	pos = tmppart.find(',');
							//}
							//if (tmppart.size() > 0) {
							//	namesmap[part1].insert(make_pair(part2, tmppart));
							//}
						}

						//outhtml << "<div>";
						//outhtml << part1 << "; ";
						//if (part2.find("UNKNOWN") == string::npos) {
						//	outhtml << "<a href=\"" << part2 << "\">" << part2 << "</a>; ";
						//}
						//else {
						//	outhtml << part2 << "; ";
						//}
						//outhtml << part3 << "</div>";
					}
				}
			}

			for (auto& it : namesmap) {
				airesults[it.first] = (int)it.second.size();
			}

			outhtml << "<div><br/>---<br/></div>";

			//outhtml << "<div>Converted response:</div><br/>";

			//for (auto& it : invertedmultimap) {
			//	tmpstr = it.second.substr(0, it.second.find(","));

			//	if (namesmap.count(tmpstr) > 0) {
			//		outhtml << "<div>";
			//		outhtml << std::fixed << std::setprecision(6);
			//		outhtml << "m/z " << it.first << ", " << it.second;
			//		outhtml << "<br/>";

			//		switch (querytype) {
			//			case 0:
			//				outhtml << airesults[tmpstr] << " name";
			//				break;
			//			case 1:
			//				outhtml << airesults[tmpstr] << " organism";
			//				break;
			//			case 2:
			//				outhtml << airesults[tmpstr] << " biological function";
			//				break;
			//			default:
			//				break;
			//		}

			//		if (airesults[tmpstr] == 1) {
			//			outhtml << " found:";
			//		}
			//		else {
			//			outhtml << "s found:";
			//		}

			//		outhtml << "<br/>";
			//		for (auto& it2 : namesmap[tmpstr]) {
			//			outhtml << it2.second;
			//			if (it2.first.find("UNKNOWN") == string::npos) {
			//				outhtml << " (<a href=\"" << it2.first << "\">" << it2.first << "</a>)";
			//			}
			//			outhtml << "<br/>";
			//		}
			//		outhtml << "</div>";
			//	}
			//}

			//outhtml << "<div>---</div><br/>";

			outhtml << "<div>Prompt:</div>";

			outhtml << "<pre>";
			istringstream inputstream2(prompt);
			while (getline(inputstream2, line)) {
				outhtml << line << endl;
			}
			outhtml << "</pre>";

			if (provider != manual) {

				outhtml << "<div>Input JSON:</div>";

				outhtml << "<pre>";
				istringstream inputstream3(QJsonDocument(doc).toJson(QJsonDocument::Indented).toStdString());
				while (getline(inputstream3, line)) {
					outhtml << line << endl;
				}
				outhtml << "</pre>";

				outhtml << "<div>Output JSON:</div>";

				outhtml << "<pre>";
				istringstream inputstream4(QJsonDocument(obj).toJson(QJsonDocument::Indented).toStdString());
				while (getline(inputstream4, line)) {
					outhtml << line << endl;
				}
				outhtml << "</pre>";

			}
		}
	}
	else {
		outhtml << "<div>Error: " << response->errorString().toStdString() << "</div>";

		outhtml << "<br/><div>---</div><br/>";

		outhtml << "<div>Prompt:</div>";

		outhtml << "<pre>";
		istringstream inputstream2(prompt);
		while (getline(inputstream2, line)) {
			outhtml << line << endl;
		}
		outhtml << "</pre>";

		outhtml << "<div>Input JSON:</div>";

		outhtml << "<pre>";
		istringstream inputstream3(QJsonDocument(doc).toJson(QJsonDocument::Indented).toStdString());
		while (getline(inputstream3, line)) {
			outhtml << line << endl;
		}
		outhtml << "</pre>";
	}

	if (progress->wasCanceled()) {
		airesults.clear();
		delete progress;
		return;
	}

	progress->setValue(100);

	//for (int i = 0; i < proxymodel->rowCount(); i++) {
	//	itemname = peakstablemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, formulacol)));
	//	aires = peakstablemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, aicol)));

	//	if (itemname && aires) {
	//		if (airesults.count(itemname->text().toStdString()) == 1) {
	//			aires->setData(QVariant::fromValue(airesults[itemname->text().toStdString()]), Qt::DisplayRole);
	//		}
	//		else {
	//			aires->setData("", Qt::DisplayRole);
	//		}
	//	}
	//}

	aisearchwidget->setHTML(outhtml.str());

	if (provider != manual) {
		response->deleteLater();
	}

	delete progress;
}

