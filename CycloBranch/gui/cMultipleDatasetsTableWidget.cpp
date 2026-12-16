#include "gui/cMultipleDatasetsTableWidget.h"
#include "core/cParameters.h"
#include "core/cTheoreticalSpectrumList.h"

#include <xercesc/framework/MemBufInputSource.hpp>

#include <QVBoxLayout>
#include <QFileDialog>
#include <QHeaderView>
#include <QProgressDialog>
#include <QKeyEvent>
#include <QIcon>
#include <QTextStream>
#include <QMenuBar>
#include <QMenu>
#include <QClipboard>
#include <QInputDialog>


void calculateLineParameterA(vector<double>& x, vector<double>& y, double& a) {
	size_t size = x.size();
	double tmp = 0;

	if (size < 1) {
		return;
	}

	a = 0;
	for (size_t i = 0; i < size; i++) {
		a += x[i] * y[i];
		tmp += x[i] * x[i];
	}

	if (tmp != 0) {
		a /= tmp;
	}
	else {
		a = 1;
	}
}


void calculateLineParameters(vector<double>& x, vector<double>& y, double& a, double& b) {
	int xsize = (int)x.size();
	int ysize = (int)y.size();

	a = 1;
	b = 0;

	if (xsize != ysize) {
		return;
	}

	//for (int i = 0; i < xsize; i++) {
	//	cout << x[i] << " " << y[i] << endl;
	//}
	//cout << endl;

	double sumx;
	double sumx2;

	double sumy;
	double sumxy;

	double n = xsize + 1;
	double tmp;

	sumx = 0;
	sumx2 = 0;

	sumy = 0;
	sumxy = 0;

	for (int j = 0; j < xsize; j++) {
		sumx += x[j];
		sumx2 += x[j] * x[j];

		sumy += y[j];
		sumxy += x[j] * y[j];
	}

	a = sumxy * n - sumy * sumx;
	tmp = sumx2 * n - sumx * sumx;
	if (tmp == 0) {
		return;
	}
	a /= tmp;

	b = sumy - a * sumx;
	tmp = n;
	if (tmp == 0) {
		return;
	}
	b /= tmp;

	//cout << "a: " << a << ", ";
	//cout << "b: " << b << endl;
}


void calculateLineParametersWithIterations(vector<double>& x, vector<double>& y, int iterations, double& a, double& b) {
	int xsize = (int)x.size();
	int ysize = (int)y.size();

	a = 1;
	b = 0;

	if (xsize != ysize) {
		return;
	}

	//for (int i = 0; i < xsize; i++) {
	//	cout << x[i] << " " << y[i] << endl;
	//}
	//cout << endl;

	double sumy2;

	double sumx;
	double sumx2;

	double sumy;
	double sumxy;

	double y2;
	double tmp;

	double S;
	double oldS = DBL_MAX;
	double olda, oldb;

	for (int i = 0; i < iterations; i++) {

		sumy2 = 0;

		sumx = 0;
		sumx2 = 0;

		sumy = 0;
		sumxy = 0;

		y2 = 0;

		for (int j = 0; j < xsize; j++) {
			if (i == 0) {
				y2 = y[j] * y[j];
			}
			else {
				y2 = a * x[j] + b;
				y2 *= y2;
			}

			sumy2 += y2;

			sumx += x[j] * y2;
			sumx2 += x[j] * x[j] * y2;

			sumy += y[j] * y2;
			sumxy += x[j] * y[j] * y2;
		}

		a = sumxy * sumy2 - sumy * sumx;
		tmp = sumx2 * sumy2 - sumx * sumx;
		if (tmp == 0) {
			return;
		}
		a /= tmp;

		b = sumy - a * sumx;
		tmp = sumy2;
		if (tmp == 0) {
			return;
		}
		b /= tmp;

		//b = 0;

		//cout << "iteration: " << i + 1 << ", ";
		//cout << "a: " << a << ", ";
		//cout << "b: " << b << endl;

		S = 0;
		for (int j = 0; j < xsize; j++) {
			tmp = y[j] - (a * x[j] + b);
			S += tmp * tmp;
		}

		//cout << "iteration: " << i + 1 << ", ";
		//cout << "S: " << S << ", oldS: " << oldS << endl;
		//cout << endl;

		if (i > 0) {
			if (oldS <= S) {
				a = olda;
				b = oldb;
				return;
			}
		}

		olda = a;
		oldb = b;
		oldS = S;

	}

	//cout << endl;
}


cMultipleDatasetsTableWidget::cMultipleDatasetsTableWidget(cGlobalPreferences* globalpreferences, QWidget* parent) {
	title = "Annotated Features Overview";

	this->globalpreferences = globalpreferences;
	this->parent = parent;

	parameters = 0;
	listoftheoreticalspectra = 0;

	setWindowTitle(title);
	setWindowIcon(QIcon(":/images/icons/features.png"));

	pubchemsearchwidget = new cPubChemSearchWidget();
	pubchemsearchwidget->hide();

	wikidatasearchwidget = new cWikidataSearchWidget();
	wikidatasearchwidget->hide();

	definecalibrationwidget = new cDefineCalibrationWidget();
	definecalibrationwidget->hide();

	connect(definecalibrationwidget, SIGNAL(calibrationRedefined()), this, SLOT(calibrationCurveRedefined()));

	calibrationchartwidget = new cCalibrationChart(globalpreferences, this);
	calibrationchartwidget->hide();

	aisettings = new cAISettingsDialog(globalpreferences);
	aisettings->hide();

	aisearchwidget = new cAISearchWidget();
	aisearchwidget->hide();

	menuBar = new QMenuBar(this);
	menuBar->setNativeMenuBar(false);
	menuFile = new QMenu(tr("&File"), this);
	menuSearch = new QMenu(tr("&Search"), this);
	menuHelp = new QMenu(tr("&Help"), this);

	datatypelabel = new QLabel();
	datatypelabel->setText("View: ");

	comboboxdatatype = new QComboBox();
	comboboxdatatype->setToolTip("Select the data to be displayed.");
	comboboxdatatype->setSizeAdjustPolicy(QComboBox::AdjustToContents);
	connect(comboboxdatatype, SIGNAL(currentIndexChanged(int)), this, SLOT(dataTypeViewChanged(int)));

	datatypehboxlayout = new QHBoxLayout();
	datatypehboxlayout->addWidget(datatypelabel);
	datatypehboxlayout->addWidget(comboboxdatatype);

	datatypewidget = new QWidget();
	datatypewidget->setLayout(datatypehboxlayout);

	peakshapelabel = new QLabel();
	peakshapelabel->setText("Peak Shape: ");

	comboboxpeakshape = new QComboBox();
	comboboxpeakshape->setToolTip("Select chromatographic peak shape to be used for area and concentration calculations:\nGaussian = basic Gaussian function,\nex-Gaussian (tailing) = Exponentially Modified Gaussian for chromatographic peaks with tailing,\nex-Gaussian (fronting) = Exponentially Modified Gaussian for chromatographic peaks with fronting.");
	comboboxpeakshape->setSizeAdjustPolicy(QComboBox::AdjustToContents);
	comboboxpeakshape->addItem("Gaussian");
	comboboxpeakshape->addItem("ex-Gaussian (tailing)");
	comboboxpeakshape->addItem("ex-Gaussian (fronting)");
	connect(comboboxpeakshape, SIGNAL(currentIndexChanged(int)), this, SLOT(peakShapeChanged(int)));

	peakshapehboxlayout = new QHBoxLayout();
	peakshapehboxlayout->addWidget(peakshapelabel);
	peakshapehboxlayout->addWidget(comboboxpeakshape);

	peakshapewidget = new QWidget();
	peakshapewidget->setLayout(peakshapehboxlayout);

	standardlabels.resize(internalstandardscount);
	comboboxesstandard.resize(internalstandardscount);
	standardhboxlayouts.resize(internalstandardscount);
	standardwidgets.resize(internalstandardscount);

	for (int i = 0; i < internalstandardscount; i++) {
		standardlabels[i] = new QLabel();

		QString lab = "Standard ";
		lab += QVariant(i + 1).toString();
		lab += ": ";
		standardlabels[i]->setText(lab);

		comboboxesstandard[i] = new QComboBox();
		if (i == 0) {
			comboboxesstandard[i]->setToolTip("Select a compound standard.");
		}
		else {
			comboboxesstandard[i]->setToolTip("Select additional standard (the peak area is added to the peak area of the first standard).");
		}
		comboboxesstandard[i]->addItem("None");
		comboboxesstandard[i]->setSizeAdjustPolicy(QComboBox::AdjustToContents);
		connect(comboboxesstandard[i], SIGNAL(currentIndexChanged(int)), this, SLOT(standardChanged(int)));

		standardhboxlayouts[i] = new QHBoxLayout();
		standardhboxlayouts[i]->addWidget(standardlabels[i]);
		standardhboxlayouts[i]->addWidget(comboboxesstandard[i]);

		standardwidgets[i] = new QWidget();
		standardwidgets[i]->setLayout(standardhboxlayouts[i]);
	}

	forcevaluelabel = new QLabel();
	forcevaluelabel->setText("If the Shape Does Not Fit: ");

	comboboxforcevalue = new QComboBox();
	comboboxforcevalue->setToolTip("Select what to do if a peak shape does not fit.");
	comboboxforcevalue->setSizeAdjustPolicy(QComboBox::AdjustToContents);
	comboboxforcevalue->addItem("Mark as DETECTED");
	comboboxforcevalue->addItem("Try to force a value");
	connect(comboboxforcevalue, SIGNAL(currentIndexChanged(int)), this, SLOT(forceValueChanged(int)));

	forcevaluehboxlayout = new QHBoxLayout();
	forcevaluehboxlayout->addWidget(forcevaluelabel);
	forcevaluehboxlayout->addWidget(comboboxforcevalue);

	forcevaluewidget = new QWidget();
	forcevaluewidget->setLayout(forcevaluehboxlayout);

	replicateslabel = new QLabel();
	replicateslabel->setText("Replicates: ");

	comboboxreplicates = new QComboBox();
	comboboxreplicates->setToolTip("Visualize biological and technical replicates separately or merge them using sample collection time (in the 'View Metabolic Curve' window).\nTechnical replicates = the same color at the same sample collection time.\nBiological replicates = different colors at the same sample collection time.");
	comboboxreplicates->setSizeAdjustPolicy(QComboBox::AdjustToContents);
	comboboxreplicates->addItem("Visualize biological and technical replicates separately");
	comboboxreplicates->addItem("Merge biological and technical replicates using sample collection time");
	connect(comboboxreplicates, SIGNAL(currentIndexChanged(int)), this, SLOT(replicatesChanged(int)));

	replicateshboxlayout = new QHBoxLayout();
	replicateshboxlayout->addWidget(replicateslabel);
	replicateshboxlayout->addWidget(comboboxreplicates);

	replicateswidget = new QWidget();
	replicateswidget->setLayout(replicateshboxlayout);

	calibrationlabely = new QLabel();
	calibrationlabely->setText("Calibration Curve: y = ");

	calibrationspinboxa = new QDoubleSpinBox();
	calibrationspinboxa->setRange(-DBL_MAX, DBL_MAX);
	calibrationspinboxa->setDecimals(6);
	calibrationspinboxa->setValue(1);
	calibrationspinboxa->setToolTip("Enter the value of 'a' in the calibration curve 'y = a*x + b'.");

	calibrationlabelx = new QLabel();
	calibrationlabelx->setText(" * x + ");

	calibrationspinboxb = new QDoubleSpinBox();
	calibrationspinboxb->setRange(-DBL_MAX, DBL_MAX);
	calibrationspinboxb->setDecimals(6);
	calibrationspinboxb->setValue(0);
	calibrationspinboxb->setToolTip("Enter the value of 'b' in the calibration curve 'y = a*x + b'.");

	calibrationsetbutton = new QPushButton("Set");
	calibrationsetbutton->setToolTip("Set the calibration curve and recalculate the table.");
	connect(calibrationsetbutton, SIGNAL(released()), this, SLOT(calibrationSetButtonReleased()));

	calibrationdefinebutton = new QPushButton("Define");
	calibrationdefinebutton->setToolTip("Define the metadata for calibration/metabolic curve and recalculate the table.");
	connect(calibrationdefinebutton, SIGNAL(released()), this, SLOT(calibrationDefineButtonReleased()));

	viewcalibrationcurvebutton = new QPushButton(" View Calibration Curve ");
	viewcalibrationcurvebutton->setToolTip("View the calibration curve.");
	connect(viewcalibrationcurvebutton, SIGNAL(released()), this, SLOT(calibrationViewButtonReleased()));
	
	viewmetaboliccurvebutton = new QPushButton(" View Metabolic Curve ");
	viewmetaboliccurvebutton->setToolTip("View the metabolic curve.");
	connect(viewmetaboliccurvebutton, SIGNAL(released()), this, SLOT(metabolicViewButtonReleased()));

	calibrationhboxlayout = new QHBoxLayout();
	calibrationhboxlayout->addWidget(calibrationlabely);
	calibrationhboxlayout->addWidget(calibrationspinboxa);
	calibrationhboxlayout->addWidget(calibrationlabelx);
	calibrationhboxlayout->addWidget(calibrationspinboxb);
	calibrationhboxlayout->addWidget(calibrationsetbutton);
	calibrationhboxlayout->addWidget(calibrationdefinebutton);
	calibrationhboxlayout->addWidget(viewcalibrationcurvebutton);
	calibrationhboxlayout->addWidget(viewmetaboliccurvebutton);

	calibrationwidget = new QWidget();
	calibrationwidget->setLayout(calibrationhboxlayout);

	columnsizelabel = new QLabel();
	columnsizelabel->setText("Column Size: ");

	columnsizespinbox = new QSpinBox();
	columnsizespinbox->setRange(10, 1000);
	columnsizespinbox->setValue(200);
	columnsizespinbox->setSingleStep(10);
	columnsizespinbox->setToolTip("Define the column size.");

	columnsizesetbutton = new QPushButton("Set");
	connect(columnsizesetbutton, SIGNAL(released()), this, SLOT(setColumnSize()));

	columnsizeresetbutton = new QPushButton("Reset");
	connect(columnsizeresetbutton, SIGNAL(released()), this, SLOT(resetColumnSize()));

	columnsizehboxlayout = new QHBoxLayout();
	columnsizehboxlayout->addWidget(columnsizelabel);
	columnsizehboxlayout->addWidget(columnsizespinbox);
	columnsizehboxlayout->addWidget(columnsizesetbutton);
	columnsizehboxlayout->addWidget(columnsizeresetbutton);

	columnsizewidget = new QWidget();
	columnsizewidget->setLayout(columnsizehboxlayout);

	database = new QTableView(this);
	databasemodel = new QStandardItemModel(0, 0, this);
	proxymodel = new cMultipleDatasetsTableProxyModel(this);
	proxymodel->setSourceModel(databasemodel);
	proxymodel->setDynamicSortFilter(false);
	database->setModel(proxymodel);
	database->setSortingEnabled(true);
	database->setSelectionBehavior(QAbstractItemView::SelectItems);
	database->setSelectionMode(QAbstractItemView::ContiguousSelection);
	database->setEditTriggers(QAbstractItemView::NoEditTriggers);
	database->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
	database->horizontalHeader()->setSectionsMovable(true);
	database->horizontalHeader()->setDefaultAlignment(Qt::AlignCenter | (Qt::Alignment)Qt::TextWordWrap);
	//database->verticalHeader()->setDefaultSectionSize(30);
	connect(database, SIGNAL(clicked(const QModelIndex&)), this, SLOT(rowClicked(const QModelIndex&)));

	toolbarFile = addToolBar(tr("File"));
				
	actionExportCSV = new QAction(QIcon(":/images/icons/csv.png"), tr("&Export to CSV"), this);
	actionExportCSV->setShortcut(QKeySequence(Qt::CTRL + Qt::Key_E));
	actionExportCSV->setToolTip("Export to CSV (Ctrl + E)");
	toolbarFile->addAction(actionExportCSV);
	connect(actionExportCSV, SIGNAL(triggered()), this, SLOT(exportToCsv()));

	actionExportDatabase = new QAction(QIcon(":/images/icons/db_export.png"), tr("Export to &Database"), this);
	actionExportDatabase->setShortcut(QKeySequence(Qt::CTRL + Qt::Key_D));
	actionExportDatabase->setToolTip("Export to Database (Ctrl + D)");
	toolbarFile->addAction(actionExportDatabase);
	connect(actionExportDatabase, SIGNAL(triggered()), this, SLOT(exportToDatabase()));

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

	addToolBarBreak();

	toolbarView = addToolBar(tr("View"));
	toolbarView->addWidget(datatypewidget);
	toolbarView->addWidget(peakshapewidget);
	toolbarView->addWidget(forcevaluewidget);
	//toolbarView->addWidget(replicateswidget);
	toolbarView->addWidget(columnsizewidget);

	addToolBarBreak();

	toolbarStandards = addToolBar(tr("Standards"));

	for (size_t i = 0; i < standardwidgets.size(); i++) {
		toolbarStandards->addWidget(standardwidgets[i]);
	}

	addToolBarBreak();

	toolbarCalibration = addToolBar(tr("Calibration"));
	toolbarCalibration->addWidget(calibrationwidget);

	menuFile->addAction(actionExportCSV);
	menuFile->addAction(actionExportDatabase);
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

	mainlayout = new QVBoxLayout();
	mainlayout->addWidget(database);

	mainwidget = new QWidget();
	mainwidget->setLayout(mainlayout);

	setCentralWidget(mainwidget);

	resize(defaultwinsizex, defaultwinsizey);

	applyGlobalPreferences(globalpreferences);

	identifieditems.clear();
	identifieditemswithmultimap.clear();

	activefileid = 0;
	
	// default datatypeview cannot be relative intensity
	// updateTable causes a bug if multiple peaks have 100% relative intensity
	datatypeview = 1;
	
	peakshape = 0;
	standards.resize(internalstandardscount, 0);
	forcevalue = 0;
	replicates = 0;
	calibrationa = 1;
	calibrationb = 0;
	systemcolumns = 0;

	internaldilutionsvector.clear();
	internaladditionalmultipliersvector.clear();

	lastkeywordswikidata.clear();
	lastwikioption = 0;

	lastkeywordspubchem.clear();
	lastpubchemoption = 0;
}


cMultipleDatasetsTableWidget::~cMultipleDatasetsTableWidget() {
	deleteTable();

	delete datatypelabel;
	delete comboboxdatatype;
	delete datatypehboxlayout;
	delete datatypewidget;

	delete peakshapelabel;
	delete comboboxpeakshape;
	delete peakshapehboxlayout;
	delete peakshapewidget;

	delete forcevaluelabel;
	delete comboboxforcevalue;
	delete forcevaluehboxlayout;
	delete forcevaluewidget;

	delete replicateslabel;
	delete comboboxreplicates;
	delete replicateshboxlayout;
	delete replicateswidget;

	for (auto& it : standardlabels) {
		delete it;
	}

	for (auto& it : comboboxesstandard) {
		delete it;
	}
	
	for (auto& it : standardhboxlayouts) {
		delete it;
	}

	for (auto& it : standardwidgets) {
		delete it;
	}

	delete calibrationlabely;
	delete calibrationspinboxa;
	delete calibrationlabelx;
	delete calibrationspinboxb;
	delete calibrationsetbutton;
	delete calibrationdefinebutton;
	delete viewcalibrationcurvebutton;
	delete viewmetaboliccurvebutton;
	delete calibrationhboxlayout;
	delete calibrationwidget;

	delete columnsizelabel;
	delete columnsizespinbox;
	delete columnsizesetbutton;
	delete columnsizeresetbutton;
	delete columnsizehboxlayout;
	delete columnsizewidget;

	delete pubchemsearchwidget;
	delete wikidatasearchwidget;
	delete definecalibrationwidget;
	delete calibrationchartwidget;

	delete aisettings;
	delete aisearchwidget;

	delete databasemodel;
	delete proxymodel;
	delete database;
	delete mainlayout;
	delete mainwidget;

	delete actionExportCSV;
	delete actionExportDatabase;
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


void cMultipleDatasetsTableWidget::closeEvent(QCloseEvent *event) {
	closeWindow();
	event->accept();
}


bool cMultipleDatasetsTableWidget::prepareToShow(cParameters* parameters, cTheoreticalSpectrumList* listoftheoreticalspectra, int activefileid) {
	QMessageBox msgBox;
	QString errstr;

	if (!parameters || !listoftheoreticalspectra || (listoftheoreticalspectra->size() == 0) || (activefileid >= listoftheoreticalspectra->size())) {
		QString errstr = "Nothing to show. Perform an analysis first (MS, LC-MS or MSI) !";
		msgBox.setText(errstr);
		msgBox.exec();
		return false;
	}

	if ((parameters->mode != dereplication) && (parameters->mode != compoundsearch)) {
		QString errstr = "This feature is available only for MS, LC-MS, and MSI data.";
		msgBox.setText(errstr);
		msgBox.exec();
		return false;
	}

	this->parameters = parameters;
	this->listoftheoreticalspectra = listoftheoreticalspectra;
	this->activefileid = activefileid;

	int numberofdatasets = listoftheoreticalspectra->size();

	deleteTable();

	if ((parameters->mode == dereplication) || (parameters->mode == compoundsearch)) {
		comboboxdatatype->blockSignals(true);

		comboboxdatatype->clear();
		comboboxdatatype->addItem("Maximum Relative Intensity");
		comboboxdatatype->addItem("Maximum Absolute Intensity");
		comboboxdatatype->addItem("PPM Error - Highest Peak");

		if ((parameters->peaklistfileformats[activefileid] != mis) && (parameters->peaklistfileformats[activefileid] != imzML)) {
			comboboxdatatype->addItem("Peak Area (Chromatogram) - All Isotopes");
			comboboxdatatype->addItem("Concentration - All Isotopes");
			comboboxdatatype->addItem("Peak Area (Chromatogram) - Highest Peak");
			comboboxdatatype->addItem("Concentration - Highest Peak");
			comboboxdatatype->addItem("Retention Time");

			for (int i = 0; i < internalstandardscount; i++) {
				standardlabels[i]->show();
				comboboxesstandard[i]->show();
			}

			peakshapelabel->show();
			comboboxpeakshape->show();

			forcevaluelabel->show();
			comboboxforcevalue->show();

			replicateslabel->show();
			comboboxreplicates->show();

			toolbarCalibration->show();

			calibrationlabely->show();
			calibrationspinboxa->show();
			calibrationlabelx->show();
			calibrationspinboxb->show();
			calibrationsetbutton->show();
			calibrationdefinebutton->show();
			viewcalibrationcurvebutton->show();
			viewmetaboliccurvebutton->show();
		}
		else {
			for (int i = 0; i < internalstandardscount; i++) {
				standardlabels[i]->hide();
				comboboxesstandard[i]->hide();
			}

			peakshapelabel->hide();
			comboboxpeakshape->hide();

			forcevaluelabel->hide();
			comboboxforcevalue->hide();

			replicateslabel->hide();
			comboboxreplicates->hide();

			toolbarCalibration->hide();

			calibrationlabely->hide();
			calibrationspinboxa->hide();
			calibrationlabelx->hide();
			calibrationspinboxb->hide();
			calibrationsetbutton->hide();
			calibrationdefinebutton->hide();
			viewcalibrationcurvebutton->hide();
			viewmetaboliccurvebutton->hide();
		}

		// default datatypeview cannot be relative intensity
		// updateTable causes a bug if multiple peaks have 100% relative intensity
		datatypeview = 1;

		if (datatypeview < comboboxdatatype->count()) {
			comboboxdatatype->setCurrentIndex(datatypeview);
		}

		comboboxdatatype->blockSignals(false);
	}

	string tmpstr;
	size_t pos;

	if (parameters->mode == dereplication) {
		systemcolumns = 10; /* 11 */
	}
	else {
		systemcolumns = 9; /* 10 */
	}

	int currentcolumn = 0;

	databasemodel->setColumnCount(numberofdatasets + systemcolumns);

	if (parameters->mode == dereplication) {
		databasemodel->setHorizontalHeaderItem(currentcolumn, new QStandardItem());
		databasemodel->horizontalHeaderItem(currentcolumn)->setText("Name");
		database->setItemDelegateForColumn(currentcolumn, new QItemDelegate());
		currentcolumn++;
	}

	databasemodel->setHorizontalHeaderItem(currentcolumn, new QStandardItem());
	databasemodel->horizontalHeaderItem(currentcolumn)->setText("Ion Type");
	database->setItemDelegateForColumn(currentcolumn, new QItemDelegate());
	currentcolumn++;

	databasemodel->setHorizontalHeaderItem(currentcolumn, new QStandardItem());
	databasemodel->horizontalHeaderItem(currentcolumn)->setText("Formula (M)");
	database->setItemDelegateForColumn(currentcolumn, new QItemDelegate());
	currentcolumn++;

	databasemodel->setHorizontalHeaderItem(currentcolumn, new QStandardItem());
	databasemodel->horizontalHeaderItem(currentcolumn)->setText("Theoretical m/z");
	database->setItemDelegateForColumn(currentcolumn, new QItemDelegate());
	currentcolumn++;

	databasemodel->setHorizontalHeaderItem(currentcolumn, new QStandardItem());
	databasemodel->horizontalHeaderItem(currentcolumn)->setText("Feature No.");
	database->setItemDelegateForColumn(currentcolumn, new QItemDelegate());
	currentcolumn++;

	databasemodel->setHorizontalHeaderItem(currentcolumn, new QStandardItem());
	databasemodel->horizontalHeaderItem(currentcolumn)->setText("PubChem Items");
	database->setItemDelegateForColumn(currentcolumn, new QItemDelegate());
	currentcolumn++;

	databasemodel->setHorizontalHeaderItem(currentcolumn, new QStandardItem());
	databasemodel->horizontalHeaderItem(currentcolumn)->setText("Wikidata Items");
	database->setItemDelegateForColumn(currentcolumn, new QItemDelegate());
	currentcolumn++;

	//databasemodel->setHorizontalHeaderItem(currentcolumn, new QStandardItem());
	//databasemodel->horizontalHeaderItem(currentcolumn)->setText("AI Items");
	//database->setItemDelegateForColumn(currentcolumn, new QItemDelegate());
	//currentcolumn++;

	databasemodel->setHorizontalHeaderItem(currentcolumn, new QStandardItem());
	databasemodel->horizontalHeaderItem(currentcolumn)->setText("Num. of Datasets");
	database->setItemDelegateForColumn(currentcolumn, new QItemDelegate());
	currentcolumn++;

	databasemodel->setHorizontalHeaderItem(currentcolumn, new QStandardItem());
	databasemodel->horizontalHeaderItem(currentcolumn)->setText("Sum of Abs. Int.");
	database->setItemDelegateForColumn(currentcolumn, new QItemDelegate());
	currentcolumn++;

	//databasemodel->setHorizontalHeaderItem(currentcolumn, new QStandardItem());
	//databasemodel->horizontalHeaderItem(currentcolumn)->setText("Metabolic Curve (Avg. Std. Dev. [%])");
	//database->setItemDelegateForColumn(currentcolumn, new QItemDelegate());
	//currentcolumn++;

	databasemodel->setHorizontalHeaderItem(currentcolumn, new QStandardItem());
	databasemodel->horizontalHeaderItem(currentcolumn)->setText("Metabolic Curve (Num. of Groups)");
	database->setItemDelegateForColumn(currentcolumn, new QItemDelegate());
	currentcolumn++;

	for (int i = 0; i < numberofdatasets; i++) {
		databasemodel->setHorizontalHeaderItem(currentcolumn, new QStandardItem());

		tmpstr = parameters->peaklistfilenames[i];
		pos = tmpstr.rfind('/');
		if (pos != string::npos) {
			pos = tmpstr.substr(0, pos).rfind('/');
			if (pos != string::npos) {
				tmpstr = tmpstr.substr(pos + 1);
			}
		}

		databasemodel->horizontalHeaderItem(currentcolumn)->setText(tmpstr.c_str());
		database->setItemDelegateForColumn(currentcolumn, new QItemDelegate());
		currentcolumn++;
	}

	// prepare the data
	identifieditems.clear();
	identifieditemswithmultimap.clear();

	vector< vector<double> > rtimes;
	vector<int> rtimeunits;

	cTheoreticalSpectrum* currentspectrum;
	cPeak* currentpeak;
	int sizei, sizej, sizek;
	string compounddesc;

	sizei = listoftheoreticalspectra->size();
	rtimes.resize(sizei);
	rtimeunits.resize(sizei);

	for (int i = 0; i < sizei; i++) {

		sizej = listoftheoreticalspectra->size(i);
		rtimes[i].resize(sizej);

		for (int j = 0; j < sizej; j++) {
			rtimes[i][j] = listoftheoreticalspectra->get(i, j).getExperimentalSpectrum().getRetentionTime();

			if (j == 0) {
				rtimeunits[i] = listoftheoreticalspectra->get(i, j).getExperimentalSpectrum().getRetentionTimeUnit();
			}

			currentspectrum = &(listoftheoreticalspectra->get(i, j));
			sizek = currentspectrum->getNumberOfPeaks();
			for (int k = 0; k < sizek; k++) {
				currentpeak = &((*currentspectrum)[k]);
				if (currentpeak->matched) {
					if (parameters->generateisotopepattern) {
						// nothing to do - the highest intensity peak (non-isotopic) is selected automatically below
					}
					else {
						if (currentpeak->isotope) {
							continue;
						}
					}

					compounddesc.clear();
					if (currentpeak->descriptionid != -1) {
						currentpeak->description = parameters->peakidtodesc[currentpeak->descriptionid];

						pos = currentpeak->description.find('>');
						if (pos != string::npos) {
							tmpstr = currentpeak->description.substr(pos + 1);
							pos = tmpstr.rfind('<');
							if (pos != string::npos) {
								compounddesc = tmpstr.substr(0, pos);
							}
						}

						pos = currentpeak->description.find(" <");
						if (pos != string::npos) {
							compounddesc += "\t";
							compounddesc += currentpeak->description.substr(0, pos);
						}

						if (parameters->mode == dereplication) {
							if ((currentpeak->compoundid >= 0) && (currentpeak->compoundid < parameters->sequencedatabase.size())) {
								compounddesc += "\t";
								compounddesc += parameters->sequencedatabase[currentpeak->compoundid].getSummaryFormula();
							}
						}

						compounddesc += "\t";

						identifieditemswithmultimap[compounddesc].insert(make_pair(i, make_pair(j, k)));
					}
				}
			}
		}
	}

	map<int, int> tempmap;

	for (auto& it : identifieditemswithmultimap) {

		for (int i = 0; i < sizei; i++) {

			pair< multimap<int, pair<int, int> >::iterator, multimap<int, pair<int, int> >::iterator> result = identifieditemswithmultimap[it.first].equal_range(i);
			tempmap.clear();

			for (multimap<int, pair<int, int> >::iterator it2 = result.first; it2 != result.second; it2++) {
				if (tempmap.count(it2->second.first) == 1) {
					if (listoftheoreticalspectra->get(i, it2->second.first)[it2->second.second].relativeintensity > listoftheoreticalspectra->get(i, it2->second.first)[tempmap[it2->second.first]].relativeintensity) {
						tempmap[it2->second.first] = it2->second.second;
					}
				}
				else {
					tempmap[it2->second.first] = it2->second.second;
				}
			}

			for (auto& it2 : tempmap) {
				if (identifieditems[it.first].count(i) == 1) {
					if (listoftheoreticalspectra->get(i, it2.first)[it2.second].matchedabsoluteintensity > listoftheoreticalspectra->get(i, identifieditems[it.first][i].first)[identifieditems[it.first][i].second].matchedabsoluteintensity) {
						identifieditems[it.first][i] = make_pair(it2.first, it2.second);
					}
				}
				else {
					identifieditems[it.first][i] = make_pair(it2.first, it2.second);
				}
			}

		}

	}

	int numberofrows = (int)identifieditems.size();
	if (numberofrows > 50000) {
		QMessageBox::StandardButton reply;
		string msg = "The table contains " + to_string(numberofrows) + " rows. Do you wish to continue ?\n\nTip: Re-run the search using adjusted search settings to limit the number of rows. You may increase the minimum threshold of relative peak intensity, the minimum m/z ratio, decrease the m/z error tolerance or limit the number of selected ion types in theoretical spectra.";
		reply = QMessageBox::question(this, appname, msg.c_str(), QMessageBox::Yes | QMessageBox::No);
		if (reply == QMessageBox::No) {
			return false;
		}
	}

	// fill the data
	QProgressDialog* progress;
	cEventFilter filter;

	progress = new QProgressDialog("Preparing the data...", "Cancel", 0, numberofrows, this);
	progress->setMinimumWidth(250);
	progress->installEventFilter(&filter);
	progress->setMinimumDuration(0);
	progress->setWindowModality(Qt::ApplicationModal);
	progress->setValue(0);

	database->setModel(0);
	proxymodel->setSourceModel(0);
	database->setSortingEnabled(false);

	double value;
	int hits;
	int featureid;
	double sumofabsint;
	int currentrow = 0;
	string datastr;

	cPeaksList eicchromatogram;
	vector<double> nys;
	vector<double> sigmas;
	vector<double> as;
	vector<double> bases;
	vector<double> taus;

	double maxheight;
	int tmpsize;
	bool badhit;
	bool maybegood;

	bool fronting = false;
	if (peakshape == 2) {
		fronting = true;
	}

	vector<double> theoreticalfeaturesmz;
	vector<double> theoreticalfeatures;
	double featurethreshold = 0.01;

	for (auto& it : identifieditems) {
		value = listoftheoreticalspectra->get(it.second.begin()->first, it.second.begin()->second.first)[it.second.begin()->second.second].mzratio;
		theoreticalfeaturesmz.push_back(value);
	}

	getTheoreticalFeatures(theoreticalfeaturesmz, theoreticalfeatures, featurethreshold);

	for (auto& it : identifieditems) {

		progress->setValue(currentrow);

		currentrow = databasemodel->rowCount();
		currentcolumn = 0;

		databasemodel->insertRow(currentrow);

		if (parameters->mode == dereplication) {
			datastr.clear();
			tmpstr = it.first;
			pos = tmpstr.find("\t");
			if (pos != string::npos) {
				datastr = tmpstr.substr(0, pos);
			}

			databasemodel->setItem(currentrow, currentcolumn, new QStandardItem());
			databasemodel->item(currentrow, currentcolumn)->setText(datastr.c_str());
			currentcolumn++;

			datastr.clear();
			tmpstr = tmpstr.substr(pos + 1);
			pos = tmpstr.find("\t");
			if (pos != string::npos) {
				datastr = tmpstr.substr(0, pos);
			}

			databasemodel->setItem(currentrow, currentcolumn, new QStandardItem());
			databasemodel->item(currentrow, currentcolumn)->setText(datastr.c_str());
			currentcolumn++;

			datastr.clear();
			tmpstr = tmpstr.substr(pos + 1);
			pos = tmpstr.find("\t");
			if (pos != string::npos) {
				datastr = tmpstr.substr(0, pos);
			}

			databasemodel->setItem(currentrow, currentcolumn, new QStandardItem());
			databasemodel->item(currentrow, currentcolumn)->setText(datastr.c_str());
			currentcolumn++;
		}
		else {
			datastr.clear();
			tmpstr = it.first;
			pos = tmpstr.find("\t");
			if (pos != string::npos) {
				datastr = tmpstr.substr(0, pos);
			}

			databasemodel->setItem(currentrow, 1, new QStandardItem());
			databasemodel->item(currentrow, 1)->setText(datastr.c_str());

			datastr.clear();
			tmpstr = tmpstr.substr(pos + 1);
			pos = tmpstr.find("\t");
			if (pos != string::npos) {
				datastr = tmpstr.substr(0, pos);
			}

			databasemodel->setItem(currentrow, 0, new QStandardItem());
			databasemodel->item(currentrow, 0)->setText(datastr.c_str());

			currentcolumn += 2;
		}

		value = listoftheoreticalspectra->get(it.second.begin()->first, it.second.begin()->second.first)[it.second.begin()->second.second].mzratio;
		databasemodel->setItem(currentrow, currentcolumn, new QStandardItem());
		databasemodel->item(currentrow, currentcolumn)->setData(QVariant::fromValue(cropPrecisionToSixDecimalsByteArray(value)), Qt::DisplayRole);
		currentcolumn++;

		featureid = findTheoreticalFeatureID(value, theoreticalfeatures, featurethreshold);
		databasemodel->setItem(currentrow, currentcolumn, new QStandardItem());
		if (featureid >= 0) {
			databasemodel->item(currentrow, currentcolumn)->setData(QVariant::fromValue(featureid + 1), Qt::DisplayRole);
		}
		currentcolumn++;

		datastr = databasemodel->item(currentrow, currentcolumn - 3)->text().toStdString();

		databasemodel->setItem(currentrow, currentcolumn, new QStandardItem());
		if (parameters->pchemresults.count(datastr) == 1) {
			databasemodel->item(currentrow, currentcolumn)->setData(QVariant::fromValue(parameters->pchemresults[datastr]), Qt::DisplayRole);
		}
		currentcolumn++;
		
		databasemodel->setItem(currentrow, currentcolumn, new QStandardItem());
		if (parameters->wikidataresults.count(datastr) == 1) {
			databasemodel->item(currentrow, currentcolumn)->setData(QVariant::fromValue(parameters->wikidataresults[datastr]), Qt::DisplayRole);
		}
		currentcolumn++;

		//databasemodel->setItem(currentrow, currentcolumn, new QStandardItem());
		//if (parameters->airesults.count(datastr) == 1) {
		//	databasemodel->item(currentrow, currentcolumn)->setData(QVariant::fromValue(parameters->airesults[datastr]), Qt::DisplayRole);
		//}
		//currentcolumn++;

		databasemodel->setItem(currentrow, currentcolumn, new QStandardItem());
		currentcolumn++;

		databasemodel->setItem(currentrow, currentcolumn, new QStandardItem());
		currentcolumn++;

		//databasemodel->setItem(currentrow, currentcolumn, new QStandardItem());
		//currentcolumn++;

		databasemodel->setItem(currentrow, currentcolumn, new QStandardItem());
		currentcolumn++;

		hits = 0;
		sumofabsint = 0;
		for (int i = systemcolumns; i < numberofdatasets + systemcolumns; i++) {
			value = 0;
			badhit = false;
			maybegood = false;
			if (it.second.count(i - systemcolumns) > 0) {
				switch (datatypeview) {
					case 0:
						value = listoftheoreticalspectra->get(i - systemcolumns, it.second[i - systemcolumns].first)[it.second[i - systemcolumns].second].matchedrelativeintensity; /* matchedmz */
						break;
					case 1:
						value = listoftheoreticalspectra->get(i - systemcolumns, it.second[i - systemcolumns].first)[it.second[i - systemcolumns].second].matchedabsoluteintensity;
						break;
					case 2:
						value = listoftheoreticalspectra->get(i - systemcolumns, it.second[i - systemcolumns].first)[it.second[i - systemcolumns].second].matchedppm;
						break;
					case 3:
					case 4:
						getEICFromMultiMap(i - systemcolumns, identifieditemswithmultimap[it.first], eicchromatogram, false);

						calculateGaussianParameters(eicchromatogram, rtimes[i - systemcolumns], rtimeunits[i - systemcolumns], true, true, nys, sigmas, as);
						
						if (peakshape > 0) {
							calculateExponentialParameters(eicchromatogram, rtimes[i - systemcolumns], rtimeunits[i - systemcolumns], true, true, fronting, 1.0, bases, taus);
						}

						maxheight = 0;
						tmpsize = eicchromatogram.size();
						for (int j = 0; j < tmpsize; j++) {
							if (eicchromatogram[j].absoluteintensity > maxheight) {
								maxheight = eicchromatogram[j].absoluteintensity;
							}
						}

						tmpsize = (int)nys.size();
						for (int j = 0; j < tmpsize; j++) {
							if (as[j] > 2 * maxheight) {
								nys[j] = 0;
								sigmas[j] = 0;
								as[j] = 0;
								badhit = true;
							}
							else {
								if (forcevalue) {
									maybegood = true;
								}
							}
						}

						if (peakshape == 0) {
							value = getGaussianAreas(sigmas, as);
						}
						else {
							value = getExponentiallyModifiedGaussianAreas(nys, as, nys, sigmas, taus, fronting);
							if (value == 0) {
								badhit = true;
							}
						}

						if (badhit && !maybegood) {
							value = -1;
						}
						break;
					case 5:
					case 6:
						getEICFromMultiMap(i - systemcolumns, identifieditemswithmultimap[it.first], eicchromatogram, true);
						calculateGaussianParameters(eicchromatogram, rtimes[i - systemcolumns], rtimeunits[i - systemcolumns], true, true, nys, sigmas, as);

						if (peakshape > 0) {
							calculateExponentialParameters(eicchromatogram, rtimes[i - systemcolumns], rtimeunits[i - systemcolumns], true, true, fronting, 1.0, bases, taus);
						}

						maxheight = 0;
						tmpsize = eicchromatogram.size();
						for (int j = 0; j < tmpsize; j++) {
							if (eicchromatogram[j].absoluteintensity > maxheight) {
								maxheight = eicchromatogram[j].absoluteintensity;
							}
						}

						tmpsize = (int)nys.size();
						for (int j = 0; j < tmpsize; j++) {
							if (as[j] > 2 * maxheight) {
								nys[j] = 0;
								sigmas[j] = 0;
								as[j] = 0;
								badhit = true;
							}
							else {
								if (forcevalue) {
									maybegood = true;
								}
							}
						}

						if (peakshape == 0) {
							value = getGaussianAreas(sigmas, as);
						}
						else {
							value = getExponentiallyModifiedGaussianAreas(nys, as, nys, sigmas, taus, fronting);
							if (value == 0) {
								badhit = true;
							}
						}

						if (badhit && !maybegood) {
							value = -1;
						}
						break;
					case 7:
						value = listoftheoreticalspectra->get(i - systemcolumns, it.second[i - systemcolumns].first).getExperimentalSpectrum().getRetentionTime();
						break;
					default:
						break;
				}

				sumofabsint += listoftheoreticalspectra->get(i - systemcolumns, it.second[i - systemcolumns].first)[it.second[i - systemcolumns].second].matchedabsoluteintensity;
			}

			databasemodel->setItem(currentrow, currentcolumn, new QStandardItem());
			if (badhit && maybegood) {
				databasemodel->item(currentrow, currentcolumn)->setBackground(Qt::lightGray);
			}
			else {
				databasemodel->item(currentrow, currentcolumn)->setBackground(Qt::white);
			}

			if (value != 0) {
				//databasemodel->item(currentrow, currentcolumn)->setBackground(Qt::yellow);
				hits++;
			}

			if (value != 0) {
				switch (datatypeview) {
					case 0:
						databasemodel->item(currentrow, currentcolumn)->setData(QVariant::fromValue(cropPrecisionToSixDecimalsByteArray(value)), Qt::DisplayRole);
						break;
					case 1:
						databasemodel->item(currentrow, currentcolumn)->setData(QVariant::fromValue(cropDecimalsByteArray(value)), Qt::DisplayRole);
						break;
					case 2:
						databasemodel->item(currentrow, currentcolumn)->setData(QVariant::fromValue(cropPrecisionToSixDecimalsByteArray(value)), Qt::DisplayRole);
						break;
					case 3:
						databasemodel->item(currentrow, currentcolumn)->setData(QVariant::fromValue(cropDecimalsByteArray(value)), Qt::DisplayRole);
						break;
					case 4:
						databasemodel->item(currentrow, currentcolumn)->setData(QVariant::fromValue(cropPrecisionToSixDecimalsByteArray(value)), Qt::DisplayRole);
						break;
					case 5:
						databasemodel->item(currentrow, currentcolumn)->setData(QVariant::fromValue(cropDecimalsByteArray(value)), Qt::DisplayRole);
						break;
					case 6:
						databasemodel->item(currentrow, currentcolumn)->setData(QVariant::fromValue(cropPrecisionToSixDecimalsByteArray(value)), Qt::DisplayRole);
						break;
					case 7:
						databasemodel->item(currentrow, currentcolumn)->setData(QVariant::fromValue(cropPrecisionToSixDecimalsByteArray(value)), Qt::DisplayRole);
						break;
					default:
						break;
				}
			}

			currentcolumn++;
		}

		databasemodel->item(currentrow, systemcolumns - 3)->setData(QVariant::fromValue(hits), Qt::DisplayRole);
		databasemodel->item(currentrow, systemcolumns - 2)->setData(QVariant::fromValue(cropDecimalsByteArray(sumofabsint)), Qt::DisplayRole);

		if (progress->wasCanceled()) {
			deleteTable();
			emit tableCancelled();
			break;
		}

	}

	double stdvalue;
	bool stdvalid;
	bool checkstandard;

	if (!progress->wasCanceled()) {

		if ((datatypeview == 3) || (datatypeview == 5)) {

			checkstandard = false;
			for (auto& it : standards) {
				if (it > 0) {
					checkstandard = true;
				}
			}

			if (checkstandard) {
				for (int j = systemcolumns; j < databasemodel->columnCount(); j++) {
					stdvalue = 0;
					stdvalid = true;
					for (auto& it : standards) {
						if (it > 0) {
							if (databasemodel->item(it - 1, j) && (databasemodel->item(it - 1, j)->data(Qt::DisplayRole).toDouble() > 0)) {
								stdvalue += databasemodel->item(it - 1, j)->data(Qt::DisplayRole).toDouble();
							}
							else {
								stdvalid = false;
							}
						}
					}

					for (int i = 0; i < databasemodel->rowCount(); i++) {
						if (databasemodel->item(i, j) && (databasemodel->item(i, j)->data(Qt::DisplayRole).toDouble() > 0)) {
							if (stdvalid && (stdvalue > 0)) {
								value = databasemodel->item(i, j)->data(Qt::DisplayRole).toDouble() / stdvalue;
								databasemodel->item(i, j)->setData(QVariant::fromValue(cropPrecisionToSixDecimalsByteArray(value)), Qt::DisplayRole);
							}
							else {
								databasemodel->item(i, j)->setText("DETECTED");
								databasemodel->item(i, j)->setBackground(Qt::lightGray);
							}
						}
					}
				}
			}
		}

		if ((datatypeview == 4) || (datatypeview == 6)) {

			checkstandard = false;
			for (auto& it : standards) {
				if (it > 0) {
					checkstandard = true;
				}
			}

			// standard selected
			if (checkstandard) {
				for (int j = systemcolumns; j < databasemodel->columnCount(); j++) {
					stdvalue = 0;
					stdvalid = true;
					for (auto& it : standards) {
						if (it > 0) {
							if (databasemodel->item(it - 1, j) && (databasemodel->item(it - 1, j)->data(Qt::DisplayRole).toDouble() > 0)) {
								stdvalue += databasemodel->item(it - 1, j)->data(Qt::DisplayRole).toDouble();
							}
							else {
								stdvalid = false;
							}
						}
					}

					for (int i = 0; i < databasemodel->rowCount(); i++) {
						if (databasemodel->item(i, j) && (databasemodel->item(i, j)->data(Qt::DisplayRole).toDouble() > 0)) {
							if (stdvalid && (stdvalue > 0) && (calibrationa > 0)) {
								value = databasemodel->item(i, j)->data(Qt::DisplayRole).toDouble() / stdvalue;
								value = (value - calibrationb) / calibrationa;
								if ((internaldilutionsvector.size() > 0) && (j - systemcolumns < internaldilutionsvector.size())) {
									value *= internaldilutionsvector[j - systemcolumns];
								}								
								if ((internaladditionalmultipliersvector.size() > 0) && (j - systemcolumns < internaladditionalmultipliersvector.size())) {
									value *= internaladditionalmultipliersvector[j - systemcolumns];
								}
								databasemodel->item(i, j)->setData(QVariant::fromValue(cropPrecisionToSixDecimalsByteArray(value)), Qt::DisplayRole);
							}
							else {
								databasemodel->item(i, j)->setText("DETECTED");
								databasemodel->item(i, j)->setBackground(Qt::lightGray);
							}
						}
					}
				}
			}
			// standard not selected
			else {
				for (int i = 0; i < databasemodel->rowCount(); i++) {
					for (int j = systemcolumns; j < databasemodel->columnCount(); j++) {
						value = 0;
						if (databasemodel->item(i, j) && (databasemodel->item(i, j)->data(Qt::DisplayRole).toDouble() > 0)) {
							value = databasemodel->item(i, j)->data(Qt::DisplayRole).toDouble();

							if (calibrationa > 0) {
								value = (value - calibrationb) / calibrationa;
								if ((internaldilutionsvector.size() > 0) && (j - systemcolumns < internaldilutionsvector.size())) {
									value *= internaldilutionsvector[j - systemcolumns];
								}
								if ((internaladditionalmultipliersvector.size() > 0) && (j - systemcolumns < internaladditionalmultipliersvector.size())) {
									value *= internaladditionalmultipliersvector[j - systemcolumns];
								}
								databasemodel->item(i, j)->setData(QVariant::fromValue(cropPrecisionToSixDecimalsByteArray(value)), Qt::DisplayRole);
							}
							else {
								databasemodel->item(i, j)->setText("DETECTED");
								databasemodel->item(i, j)->setBackground(Qt::lightGray);
							}
						}
					}
				}
			}
		}

		if ((datatypeview == 3) || (datatypeview == 4) || (datatypeview == 5) || (datatypeview == 6)) {
			// clear badhits + concentrations below zero
			for (int i = 0; i < databasemodel->rowCount(); i++) {
				for (int j = systemcolumns; j < databasemodel->columnCount(); j++) {
					if (databasemodel->item(i, j) && (databasemodel->item(i, j)->data(Qt::DisplayRole).toDouble() < 0)) {
						databasemodel->item(i, j)->setText("DETECTED");
						databasemodel->item(i, j)->setBackground(Qt::lightGray);
					}
				}
			}
		}

	}

	proxymodel->setSourceModel(databasemodel);
	database->setModel(proxymodel);
	database->setSortingEnabled(true);
	proxymodel->sort(-1);

	if (!progress->wasCanceled()) {
		for (int i = 0; i < databasemodel->columnCount(); i++) {
			database->resizeColumnToContents(i);
		}
	}

	vector<string> filenames;
	for (int i = systemcolumns; i < numberofdatasets + systemcolumns; i++) {
		filenames.push_back(databasemodel->horizontalHeaderItem(i)->text().toStdString());
	}

	vector<string> compounds;
	string compound;
	int rowcount = databasemodel->rowCount();
	for (int i = 0; i < rowcount; i++) {
		compound.clear();
		if (parameters->mode == dereplication) {
			compound = databasemodel->item(i, 0)->text().toStdString();
			compound += ", ";
			compound += databasemodel->item(i, 1)->text().toStdString();
			compound += ", ";
			compound += databasemodel->item(i, 2)->text().toStdString();
		}
		else {
			compound = databasemodel->item(i, 0)->text().toStdString();
			compound += ", ";
			compound += databasemodel->item(i, 1)->text().toStdString();
		}
		compounds.push_back(compound);
	}

	definecalibrationwidget->prepareWidget(filenames, compounds);

	vector<double> tmpx;
	vector<double> tmpy;

	vector< vector<double> > tmpmedvectory;
	vector<double> tmpymed;
	vector<double> tmpymedq1;
	vector<double> tmpymedq3;
	vector<double> tmpymedmin;
	vector<double> tmpymedmax;

	vector<double> tmpsd;

	calibrationchartwidget->setLineParameters(0, calibrationa, calibrationb, tmpx, tmpy, tmpmedvectory, tmpymed, tmpymedq1, tmpymedq3, tmpymedmin, tmpymedmax, tmpsd);

	progress->setValue(numberofrows);
	delete progress;

	return true;
}


void cMultipleDatasetsTableWidget::updateTable() {
	QMessageBox msgBox;
	QString errstr;

	if (!parameters || !listoftheoreticalspectra || (listoftheoreticalspectra->size() == 0) || (activefileid >= listoftheoreticalspectra->size())) {
		QString errstr = "Nothing to show. Perform an analysis first (MS, LC-MS or MSI) !";
		msgBox.setText(errstr);
		msgBox.exec();
		return;
	}

	if ((parameters->mode != dereplication) && (parameters->mode != compoundsearch)) {
		QString errstr = "This feature is available only for MS, LC-MS, and MSI data.";
		msgBox.setText(errstr);
		msgBox.exec();
		return;
	}

	int numberofdatasets = listoftheoreticalspectra->size();

	string tmpstr;
	size_t pos;

	if (parameters->mode == dereplication) {
		systemcolumns = 10; /* 11 */
	}
	else {
		systemcolumns = 9; /* 10 */
	}

	int currentcolumn = 0;

	vector< vector<double> > rtimes;
	vector<int> rtimeunits;

	int sizei, sizej;
	string compounddesc;

	sizei = listoftheoreticalspectra->size();
	rtimes.resize(sizei);
	rtimeunits.resize(sizei);
	for (int i = 0; i < sizei; i++) {
		sizej = listoftheoreticalspectra->size(i);
		rtimes[i].resize(sizej);
		for (int j = 0; j < sizej; j++) {
			rtimes[i][j] = listoftheoreticalspectra->get(i, j).getExperimentalSpectrum().getRetentionTime();

			if (j == 0) {
				rtimeunits[i] = listoftheoreticalspectra->get(i, j).getExperimentalSpectrum().getRetentionTimeUnit();
			}
		}
	}

	int numberofrows = (int)identifieditems.size();

	// fill the data
	QProgressDialog* progress;
	cEventFilter filter;

	progress = new QProgressDialog("Updating the data...", /*"Cancel"*/0, 0, numberofrows, this);
	progress->setMinimumWidth(250);
	progress->installEventFilter(&filter);
	progress->setMinimumDuration(0);
	progress->setWindowModality(Qt::ApplicationModal);
	progress->setValue(0);

	double value;
	int hits;
	double sumofabsint;
	int currentrow = -1;
	string datastr;

	cPeaksList eicchromatogram;
	vector<double> nys;
	vector<double> sigmas;
	vector<double> as;
	vector<double> bases;
	vector<double> taus;

	double maxheight;
	int tmpsize;
	bool badhit;
	bool maybegood;

	bool fronting = false;
	if (peakshape == 2) {
		fronting = true;
	}

	for (auto& it : identifieditems) {

		progress->setValue(currentrow);

		currentrow++;
		currentcolumn = 0;

		if (parameters->mode == dereplication) {
			datastr.clear();
			tmpstr = it.first;
			pos = tmpstr.find("\t");
			if (pos != string::npos) {
				datastr = tmpstr.substr(0, pos);
			}

			databasemodel->item(currentrow, currentcolumn)->setText(datastr.c_str());
			currentcolumn++;

			datastr.clear();
			tmpstr = tmpstr.substr(pos + 1);
			pos = tmpstr.find("\t");
			if (pos != string::npos) {
				datastr = tmpstr.substr(0, pos);
			}

			databasemodel->item(currentrow, currentcolumn)->setText(datastr.c_str());
			currentcolumn++;

			datastr.clear();
			tmpstr = tmpstr.substr(pos + 1);
			pos = tmpstr.find("\t");
			if (pos != string::npos) {
				datastr = tmpstr.substr(0, pos);
			}

			databasemodel->item(currentrow, currentcolumn)->setText(datastr.c_str());
			currentcolumn++;
		}
		else {
			datastr.clear();
			tmpstr = it.first;
			pos = tmpstr.find("\t");
			if (pos != string::npos) {
				datastr = tmpstr.substr(0, pos);
			}

			databasemodel->item(currentrow, 1)->setText(datastr.c_str());

			datastr.clear();
			tmpstr = tmpstr.substr(pos + 1);
			pos = tmpstr.find("\t");
			if (pos != string::npos) {
				datastr = tmpstr.substr(0, pos);
			}

			databasemodel->item(currentrow, 0)->setText(datastr.c_str());

			currentcolumn += 2;
		}

		value = listoftheoreticalspectra->get(it.second.begin()->first, it.second.begin()->second.first)[it.second.begin()->second.second].mzratio;
		databasemodel->item(currentrow, currentcolumn)->setData(QVariant::fromValue(cropPrecisionToSixDecimalsByteArray(value)), Qt::DisplayRole);
		currentcolumn += 2;

		datastr = databasemodel->item(currentrow, currentcolumn - 3)->text().toStdString();

		if (parameters->pchemresults.count(datastr) == 1) {
			databasemodel->item(currentrow, currentcolumn)->setData(QVariant::fromValue(parameters->pchemresults[datastr]), Qt::DisplayRole);
		}
		currentcolumn++;

		if (parameters->wikidataresults.count(datastr) == 1) {
			databasemodel->item(currentrow, currentcolumn)->setData(QVariant::fromValue(parameters->wikidataresults[datastr]), Qt::DisplayRole);
		}
		currentcolumn++;

		//if (parameters->airesults.count(datastr) == 1) {
		//	databasemodel->item(currentrow, currentcolumn)->setData(QVariant::fromValue(parameters->airesults[datastr]), Qt::DisplayRole);
		//}
		//currentcolumn++;

		currentcolumn += 3;

		hits = 0;
		sumofabsint = 0;
		for (int i = systemcolumns; i < numberofdatasets + systemcolumns; i++) {
			value = 0;
			badhit = false;
			maybegood = false;
			if (it.second.count(i - systemcolumns) > 0) {
				switch (datatypeview) {
					case 0:
						value = listoftheoreticalspectra->get(i - systemcolumns, it.second[i - systemcolumns].first)[it.second[i - systemcolumns].second].matchedrelativeintensity; /* matchedmz */
						break;
					case 1:
						value = listoftheoreticalspectra->get(i - systemcolumns, it.second[i - systemcolumns].first)[it.second[i - systemcolumns].second].matchedabsoluteintensity;
						break;
					case 2:
						value = listoftheoreticalspectra->get(i - systemcolumns, it.second[i - systemcolumns].first)[it.second[i - systemcolumns].second].matchedppm;
						break;
					case 3:
					case 4:
						getEICFromMultiMap(i - systemcolumns, identifieditemswithmultimap[it.first], eicchromatogram, false);

						calculateGaussianParameters(eicchromatogram, rtimes[i - systemcolumns], rtimeunits[i - systemcolumns], true, true, nys, sigmas, as);

						if (peakshape > 0) {
							calculateExponentialParameters(eicchromatogram, rtimes[i - systemcolumns], rtimeunits[i - systemcolumns], true, true, fronting, 1.0, bases, taus);
						}

						maxheight = 0;
						tmpsize = eicchromatogram.size();
						for (int j = 0; j < tmpsize; j++) {
							if (eicchromatogram[j].absoluteintensity > maxheight) {
								maxheight = eicchromatogram[j].absoluteintensity;
							}
						}

						tmpsize = (int)nys.size();
						for (int j = 0; j < tmpsize; j++) {
							if (as[j] > 2 * maxheight) {
								nys[j] = 0;
								sigmas[j] = 0;
								as[j] = 0;
								badhit = true;
							}
							else {
								if (forcevalue) {
									maybegood = true;
								}
							}
						}

						if (peakshape == 0) {
							value = getGaussianAreas(sigmas, as);
						}
						else {
							value = getExponentiallyModifiedGaussianAreas(nys, as, nys, sigmas, taus, fronting);
							if (value == 0) {
								badhit = true;
							}
						}

						if (badhit && !maybegood) {
							value = -1;
						}
						break;
					case 5:
					case 6:
						getEICFromMultiMap(i - systemcolumns, identifieditemswithmultimap[it.first], eicchromatogram, true);
						calculateGaussianParameters(eicchromatogram, rtimes[i - systemcolumns], rtimeunits[i - systemcolumns], true, true, nys, sigmas, as);

						if (peakshape > 0) {
							calculateExponentialParameters(eicchromatogram, rtimes[i - systemcolumns], rtimeunits[i - systemcolumns], true, true, fronting, 1.0, bases, taus);
						}

						maxheight = 0;
						tmpsize = eicchromatogram.size();
						for (int j = 0; j < tmpsize; j++) {
							if (eicchromatogram[j].absoluteintensity > maxheight) {
								maxheight = eicchromatogram[j].absoluteintensity;
							}
						}

						tmpsize = (int)nys.size();
						for (int j = 0; j < tmpsize; j++) {
							if (as[j] > 2 * maxheight) {
								nys[j] = 0;
								sigmas[j] = 0;
								as[j] = 0;
								badhit = true;
							}
							else {
								if (forcevalue) {
									maybegood = true;
								}
							}
						}

						if (peakshape == 0) {
							value = getGaussianAreas(sigmas, as);
						}
						else {
							value = getExponentiallyModifiedGaussianAreas(nys, as, nys, sigmas, taus, fronting);
							if (value == 0) {
								badhit = true;
							}
						}

						if (badhit && !maybegood) {
							value = -1;
						}
						break;
					case 7:
						value = listoftheoreticalspectra->get(i - systemcolumns, it.second[i - systemcolumns].first).getExperimentalSpectrum().getRetentionTime();
						break;
					default:
						break;
				}

				sumofabsint += listoftheoreticalspectra->get(i - systemcolumns, it.second[i - systemcolumns].first)[it.second[i - systemcolumns].second].matchedabsoluteintensity;
			}

			if (badhit && maybegood) {
				databasemodel->item(currentrow, currentcolumn)->setBackground(Qt::lightGray);
			}
			else {
				databasemodel->item(currentrow, currentcolumn)->setBackground(Qt::white);
			}

			if (value != 0) {
				hits++;
			}

			if (value != 0) {
				switch (datatypeview) {
					case 0:
						databasemodel->item(currentrow, currentcolumn)->setData(QVariant::fromValue(cropPrecisionToSixDecimalsByteArray(value)), Qt::DisplayRole);
						break;
					case 1:
						databasemodel->item(currentrow, currentcolumn)->setData(QVariant::fromValue(cropDecimalsByteArray(value)), Qt::DisplayRole);
						break;
					case 2:
						databasemodel->item(currentrow, currentcolumn)->setData(QVariant::fromValue(cropPrecisionToSixDecimalsByteArray(value)), Qt::DisplayRole);
						break;
					case 3:
						databasemodel->item(currentrow, currentcolumn)->setData(QVariant::fromValue(cropDecimalsByteArray(value)), Qt::DisplayRole);
						break;
					case 4:
						databasemodel->item(currentrow, currentcolumn)->setData(QVariant::fromValue(cropPrecisionToSixDecimalsByteArray(value)), Qt::DisplayRole);
						break;
					case 5:
						databasemodel->item(currentrow, currentcolumn)->setData(QVariant::fromValue(cropDecimalsByteArray(value)), Qt::DisplayRole);
						break;
					case 6:
						databasemodel->item(currentrow, currentcolumn)->setData(QVariant::fromValue(cropPrecisionToSixDecimalsByteArray(value)), Qt::DisplayRole);
						break;
					case 7:
						databasemodel->item(currentrow, currentcolumn)->setData(QVariant::fromValue(cropPrecisionToSixDecimalsByteArray(value)), Qt::DisplayRole);
						break;
					default:
						break;
				}
			}

			currentcolumn++;
		}

		databasemodel->item(currentrow, systemcolumns - 3)->setData(QVariant::fromValue(hits), Qt::DisplayRole);
		databasemodel->item(currentrow, systemcolumns - 2)->setData(QVariant::fromValue(cropDecimalsByteArray(sumofabsint)), Qt::DisplayRole);

		//if (progress->wasCanceled()) {
		//	break;
		//}

	}

	double stdvalue;
	bool stdvalid;
	bool checkstandard;

	//if (!progress->wasCanceled()) {

		if ((datatypeview == 3) || (datatypeview == 5)) {

			checkstandard = false;
			for (auto& it : standards) {
				if (it > 0) {
					checkstandard = true;
				}
			}

			if (checkstandard) {
				for (int j = systemcolumns; j < databasemodel->columnCount(); j++) {
					stdvalue = 0;
					stdvalid = true;
					for (auto& it : standards) {
						if (it > 0) {
							if (databasemodel->item(it - 1, j) && (databasemodel->item(it - 1, j)->data(Qt::DisplayRole).toDouble() > 0)) {
								stdvalue += databasemodel->item(it - 1, j)->data(Qt::DisplayRole).toDouble();
							}
							else {
								stdvalid = false;
							}
						}
					}

					for (int i = 0; i < databasemodel->rowCount(); i++) {
						if (databasemodel->item(i, j) && (databasemodel->item(i, j)->data(Qt::DisplayRole).toDouble() > 0)) {
							if (stdvalid && (stdvalue > 0)) {
								value = databasemodel->item(i, j)->data(Qt::DisplayRole).toDouble() / stdvalue;
								databasemodel->item(i, j)->setData(QVariant::fromValue(cropPrecisionToSixDecimalsByteArray(value)), Qt::DisplayRole);
							}
							else {
								databasemodel->item(i, j)->setText("DETECTED");
								databasemodel->item(i, j)->setBackground(Qt::lightGray);
							}
						}
					}
				}
			}
		}

		if ((datatypeview == 4) || (datatypeview == 6)) {

			checkstandard = false;
			for (auto& it : standards) {
				if (it > 0) {
					checkstandard = true;
				}
			}

			// standard selected
			if (checkstandard) {
				for (int j = systemcolumns; j < databasemodel->columnCount(); j++) {
					stdvalue = 0;
					stdvalid = true;
					for (auto& it : standards) {
						if (it > 0) {
							if (databasemodel->item(it - 1, j) && (databasemodel->item(it - 1, j)->data(Qt::DisplayRole).toDouble() > 0)) {
								stdvalue += databasemodel->item(it - 1, j)->data(Qt::DisplayRole).toDouble();
							}
							else {
								stdvalid = false;
							}
						}
					}

					for (int i = 0; i < databasemodel->rowCount(); i++) {
						if (databasemodel->item(i, j) && (databasemodel->item(i, j)->data(Qt::DisplayRole).toDouble() > 0)) {
							if (stdvalid && (stdvalue > 0) && (calibrationa > 0)) {
								value = databasemodel->item(i, j)->data(Qt::DisplayRole).toDouble() / stdvalue;
								value = (value - calibrationb) / calibrationa;
								if ((internaldilutionsvector.size() > 0) && (j - systemcolumns < internaldilutionsvector.size())) {
									value *= internaldilutionsvector[j - systemcolumns];
								}
								if ((internaladditionalmultipliersvector.size() > 0) && (j - systemcolumns < internaladditionalmultipliersvector.size())) {
									value *= internaladditionalmultipliersvector[j - systemcolumns];
								}
								databasemodel->item(i, j)->setData(QVariant::fromValue(cropPrecisionToSixDecimalsByteArray(value)), Qt::DisplayRole);
							}
							else {
								databasemodel->item(i, j)->setText("DETECTED");
								databasemodel->item(i, j)->setBackground(Qt::lightGray);
							}
						}
					}
				}
			}
			// standard not selected
			else {
				for (int i = 0; i < databasemodel->rowCount(); i++) {
					for (int j = systemcolumns; j < databasemodel->columnCount(); j++) {
						value = 0;
						if (databasemodel->item(i, j) && (databasemodel->item(i, j)->data(Qt::DisplayRole).toDouble() > 0)) {
							value = databasemodel->item(i, j)->data(Qt::DisplayRole).toDouble();

							if (calibrationa > 0) {
								value = (value - calibrationb) / calibrationa;
								if ((internaldilutionsvector.size() > 0) && (j - systemcolumns < internaldilutionsvector.size())) {
									value *= internaldilutionsvector[j - systemcolumns];
								}
								if ((internaladditionalmultipliersvector.size() > 0) && (j - systemcolumns < internaladditionalmultipliersvector.size())) {
									value *= internaladditionalmultipliersvector[j - systemcolumns];
								}
								databasemodel->item(i, j)->setData(QVariant::fromValue(cropPrecisionToSixDecimalsByteArray(value)), Qt::DisplayRole);
							}
							else {
								databasemodel->item(i, j)->setText("DETECTED");
								databasemodel->item(i, j)->setBackground(Qt::lightGray);
							}
						}
					}
				}
			}
		}

		if ((datatypeview == 3) || (datatypeview == 4) || (datatypeview == 5) || (datatypeview == 6)) {
			// clear badhits + concentrations below zero
			for (int i = 0; i < databasemodel->rowCount(); i++) {
				for (int j = systemcolumns; j < databasemodel->columnCount(); j++) {
					if (databasemodel->item(i, j) && (databasemodel->item(i, j)->data(Qt::DisplayRole).toDouble() < 0)) {
						databasemodel->item(i, j)->setText("DETECTED");
						databasemodel->item(i, j)->setBackground(Qt::lightGray);
					}
				}
			}
		}

	//}

	progress->setValue(numberofrows);
	delete progress;

	if (database->selectionModel()->selectedIndexes().count() > 0) {
		if (proxymodel->mapToSource(database->selectionModel()->selectedIndexes()[0]).column() >= systemcolumns) {
			rowClicked(database->selectionModel()->selectedIndexes()[0]);
		}
	}
}


void cMultipleDatasetsTableWidget::resetStandard() {
	standards.clear();
	standards.resize(internalstandardscount, 0);
}


void cMultipleDatasetsTableWidget::updateListofStandards() {
	if (!parameters) {
		return;
	}

	for (auto& it : comboboxesstandard) {
		it->blockSignals(true);
		it->clear();
		it->addItem("None");
	}

	string tmpstr;
	for (int i = 0; i < databasemodel->rowCount(); i++) {
		tmpstr.clear();

		if (parameters->mode == dereplication) {
			if (databasemodel->item(i, 0)) {
				tmpstr += databasemodel->item(i, 0)->text().toStdString();
				tmpstr += ", ";
			}
			if (databasemodel->item(i, 1)) {
				tmpstr += databasemodel->item(i, 1)->text().toStdString();
				tmpstr += ", ";
			}
			if (databasemodel->item(i, 2)) {
				tmpstr += databasemodel->item(i, 2)->text().toStdString();
			}

			for (auto& it : comboboxesstandard) {
				it->addItem(tmpstr.c_str());
			}
		}

		if (parameters->mode == compoundsearch) {
			if (databasemodel->item(i, 0)) {
				tmpstr += databasemodel->item(i, 0)->text().toStdString();
				tmpstr += ", ";
			}
			if (databasemodel->item(i, 1)) {
				tmpstr += databasemodel->item(i, 1)->text().toStdString();
			}

			for (auto& it : comboboxesstandard) {
				it->addItem(tmpstr.c_str());
			}
		}
	}

	for (auto& it : comboboxesstandard) {
		it->blockSignals(false);
	}
}


void cMultipleDatasetsTableWidget::deleteTable() {
	for (int i = 0; i < databasemodel->columnCount(); i++) {
		if (database->itemDelegateForColumn(i)) {
			delete database->itemDelegateForColumn(i);
		}
	}
	databasemodel->clear();
}


void cMultipleDatasetsTableWidget::clearDilutionsVector() {
	internaldilutionsvector.clear();
}


void cMultipleDatasetsTableWidget::clearAdditionalMultipliersVector() {
	internaladditionalmultipliersvector.clear();
}


void cMultipleDatasetsTableWidget::applyGlobalPreferences(cGlobalPreferences* globalpreferences) {
	if (globalpreferences) {
		if (lastdirexporttocsv.right(4).compare(".csv", Qt::CaseInsensitive) != 0) {
			lastdirexporttocsv = globalpreferences->exportcsvdefaultdir;
		}
		if (lastdirexportdatabase.right(4).compare(".txt", Qt::CaseInsensitive) != 0) {
			lastdirexportdatabase = globalpreferences->sequencesdefaultdir;
		}
	}

	aisettings->applyGlobalPreferences();
}


cPubChemSearchWidget* cMultipleDatasetsTableWidget::getPubChemSearchWidget() {
	return pubchemsearchwidget;
}


cWikidataSearchWidget* cMultipleDatasetsTableWidget::getWikidataSearchWidget() {
	return wikidatasearchwidget;
}


cAISearchWidget* cMultipleDatasetsTableWidget::getAISearchWidget() {
	return aisearchwidget;
}


cDefineCalibrationWidget* cMultipleDatasetsTableWidget::getDefineCalibrationWidget() {
	return definecalibrationwidget;
}


cCalibrationChart* cMultipleDatasetsTableWidget::getCalibrationChartWidget() {
	return calibrationchartwidget;
}


void cMultipleDatasetsTableWidget::getTheoreticalFeatures(vector<double>& mz, vector<double>& features, double featurethreshold) {
	if (!parameters) {
		return;
	}

	// initialize clusters
	vector< vector<double> > clusters;
	size_t mzsize = mz.size();
	size_t ksize;
	double avgmz;

	clusters.resize(mzsize);
	for (size_t i = 0; i < mzsize; i++) {
		clusters[i].push_back(mz[i]);
	}

	// merge clusters
	for (size_t i = 0; i < mzsize; i++) {
		if (clusters[i].size() == 0) {
			continue;
		}
		for (size_t j = i + 1; j < mzsize; j++) {
			if (clusters[j].size() == 0) {
				continue;
			}

			ksize = clusters[i].size();
			for (size_t k = 0; k < ksize; k++) {
				//if (isInPpmMassErrorTolerance(clusters[j][0], clusters[i][k], parameters->fragmentmasserrortolerance)) {
				if (fabs(clusters[j][0] - clusters[i][k]) <= featurethreshold) {
					clusters[i].push_back(clusters[j][0]);
					clusters[j].clear();
					break;
				}
			}
		}
	}

	features.clear();
	for (size_t i = 0; i < mzsize; i++) {
		if (clusters[i].size() == 0) {
			continue;
		}
		if (clusters[i].size() == 1) {
			features.push_back(clusters[i][0]);
		}
		if (clusters[i].size() > 1) {
			avgmz = 0;
			for (auto& it : clusters[i]) {
				avgmz += it;
			}
			avgmz /= clusters[i].size();

			features.push_back(avgmz);
		}
	}

	sort(features.begin(), features.end());
}


void cMultipleDatasetsTableWidget::getEICFromMultiMap(int datafileid, multimap<int, pair<int, int> >& compoundmultimap, cPeaksList& eicchromatogram, bool highestpeaks) {
	eicchromatogram.clear();

	int size = listoftheoreticalspectra->size(datafileid);
	eicchromatogram.resize(size);
	for (int i = 0; i < size; i++) {
		eicchromatogram[i].clear();
		eicchromatogram[i].mzratio = (double)(i + 1);
		eicchromatogram[i].absoluteintensity = 0;
	}

	pair< multimap<int, pair<int, int> >::iterator, multimap<int, pair<int, int> >::iterator> result = compoundmultimap.equal_range(datafileid);
	map<int, int> tempmap;

	if (highestpeaks) {
		for (multimap<int, pair<int, int> >::iterator it = result.first; it != result.second; it++) {
			if (tempmap.count(it->second.first) == 1) {
				if (listoftheoreticalspectra->get(datafileid, it->second.first)[it->second.second].relativeintensity > listoftheoreticalspectra->get(datafileid, it->second.first)[tempmap[it->second.first]].relativeintensity) {
					tempmap[it->second.first] = it->second.second;
				}
			}
			else {
				tempmap[it->second.first] = it->second.second;
			}
		}

		for (auto& it : tempmap) {
			if (listoftheoreticalspectra->get(datafileid, it.first)[it.second].matchedabsoluteintensity > eicchromatogram[it.first].absoluteintensity) {
				eicchromatogram[it.first].absoluteintensity = listoftheoreticalspectra->get(datafileid, it.first)[it.second].matchedabsoluteintensity;
			}
		}
	}
	else {
		for (multimap<int, pair<int, int> >::iterator it = result.first; it != result.second; it++) {
			eicchromatogram[it->second.first].absoluteintensity += listoftheoreticalspectra->get(datafileid, it->second.first)[it->second.second].matchedabsoluteintensity;
		}
	}

	eicchromatogram.normalizeIntenzity();
}


int cMultipleDatasetsTableWidget::findTheoreticalFeatureID(double value, vector<double>& features, double threshold) {
	size_t left = 0;
	size_t right = features.size() - 1;
	size_t m;

	while (left <= right) {
		m = (left + right) / 2;
		if (fabs(value - features[m]) <= threshold) {
			return (int)m;
		}
		if (value < features[m]) {
			right = m - 1;
		}
		else {
			left = m + 1;
		}
	}

	return -1;
}


double cMultipleDatasetsTableWidget::getXValueFromEquation(double yvalue, double a, double b) {
	double xvalue = yvalue - b;
	if (a != 0) {
		xvalue /= a;
	}
	else {
		xvalue = 0;
	}
	return xvalue;
}


void cMultipleDatasetsTableWidget::keyPressEvent(QKeyEvent *event) {
	if ((event->key() == Qt::Key_Enter) || (event->key() == Qt::Key_Return)) {
		if (calibrationspinboxa->hasFocus() || calibrationspinboxb->hasFocus() || calibrationsetbutton->hasFocus()) {
			calibrationSetButtonReleased();
		}
		else {
			if (database->selectionModel()->selectedIndexes().count() > 0) {
				rowClicked(database->selectionModel()->selectedIndexes()[0]);
			}
		}
    }

	if ((event->modifiers() == Qt::ControlModifier) && (event->key() == Qt::Key_C)) {
		QModelIndexList selectedindexes = database->selectionModel()->selectedIndexes();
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

			item = databasemodel->itemFromIndex(proxymodel->mapToSource(selectedindexes[i]));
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


void cMultipleDatasetsTableWidget::closeWindow() {
	pubchemsearchwidget->hide();
	definecalibrationwidget->hide();
	calibrationchartwidget->hide();
	hide();
}


void cMultipleDatasetsTableWidget::exportToCsv() {
	QString filename = QFileDialog::getSaveFileName(this, tr("Export to CSV"), lastdirexporttocsv, tr("Files (*.csv)"));

	if (!filename.isEmpty()) {
		lastdirexporttocsv = filename;

		QProgressDialog progress("Exporting CSV file...", "Cancel", 0, proxymodel->rowCount(), this);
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

		for (int i = 0; i < databasemodel->columnCount(); i++) {
			out << "\"" << databasemodel->horizontalHeaderItem(i)->text() << "\"";
			if (i < databasemodel->columnCount() - 1) {
				out << ",";
			}
		}
		out << endl;

		QStandardItem* item;
		string str;
		for (int i = 0; i < proxymodel->rowCount(); i++) {

			for (int j = 0; j < databasemodel->columnCount(); j++) {
				item = databasemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, j)));
				if (item) {
					str = item->data(Qt::DisplayRole).toString().toStdString();
					out << "\"" << stripHTML(str).c_str() << "\"";
					if (j < databasemodel->columnCount() - 1) {
						out << ",";
					}
				}
				else {
					if (j < databasemodel->columnCount() - 1) {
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


void cMultipleDatasetsTableWidget::exportToDatabase() {
	
	if (!parameters) {
		return;
	}

	if (parameters->mode != compoundsearch) {
		QMessageBox msgBox;
		QString msg = "The feature is available only in 'Compound Search - MS, LC-MS, MSI' mode !";
		msgBox.setText(msg);
		msgBox.exec();
		return;
	}

	QString filename = QFileDialog::getSaveFileName(this, tr("Export Database"), lastdirexportdatabase, tr("Files (*.txt)"));

	if (!filename.isEmpty()) {
		lastdirexportdatabase = filename;

		set<string> formulas;
		QStandardItem* item;

		for (int i = 0; i < proxymodel->rowCount(); i++) {
			item = databasemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, 1)));
			if (item) {
				formulas.insert(item->text().toStdString());
			}
		}

		cSequenceDatabase seqdb;
		cSequence seq;

		seq.setPeptideType(other);
		for (auto& it : formulas) {
			seq.setName(it);
			seq.setSummaryFormula(it);
			seqdb.push_back(seq);
		}

		ofstream output;
		output.open(filename.toStdString());
		seqdb.storeToPlainTextStream(output, false);
		output.close();
	}

}


void cMultipleDatasetsTableWidget::dataTypeViewChanged(int index) {
	datatypeview = index;
	updateTable();

	vector<double> tmpx;
	vector<double> tmpy;

	vector< vector<double> > tmpmedvectory;
	vector<double> tmpymed;
	vector<double> tmpymedq1;
	vector<double> tmpymedq3;
	vector<double> tmpymedmin;
	vector<double> tmpymedmax;

	vector<double> tmpsd;

	calibrationchartwidget->setLineParameters(0, calibrationa, calibrationb, tmpx, tmpy, tmpmedvectory, tmpymed, tmpymedq1, tmpymedq3, tmpymedmin, tmpymedmax, tmpsd);
}


void cMultipleDatasetsTableWidget::peakShapeChanged(int index) {
	peakshape = index;
	updateTable();

	vector<double> tmpx;
	vector<double> tmpy;

	vector< vector<double> > tmpmedvectory;
	vector<double> tmpymed;
	vector<double> tmpymedq1;
	vector<double> tmpymedq3;
	vector<double> tmpymedmin;
	vector<double> tmpymedmax;

	vector<double> tmpsd;

	calibrationchartwidget->setLineParameters(0, calibrationa, calibrationb, tmpx, tmpy, tmpmedvectory, tmpymed, tmpymedq1, tmpymedq3, tmpymedmin, tmpymedmax, tmpsd);
}


void cMultipleDatasetsTableWidget::standardChanged(int index) {
	if (standards.size() != comboboxesstandard.size()) {
		return;
	}

	for (size_t i = 0; i < comboboxesstandard.size(); i++) {
		standards[i] = comboboxesstandard[i]->currentIndex();
	}

	updateTable();

	vector<double> tmpx;
	vector<double> tmpy;

	vector< vector<double> > tmpmedvectory;
	vector<double> tmpymed;
	vector<double> tmpymedq1;
	vector<double> tmpymedq3;
	vector<double> tmpymedmin;
	vector<double> tmpymedmax;

	vector<double> tmpsd;

	calibrationchartwidget->setLineParameters(0, calibrationa, calibrationb, tmpx, tmpy, tmpmedvectory, tmpymed, tmpymedq1, tmpymedq3, tmpymedmin, tmpymedmax, tmpsd);
}


void cMultipleDatasetsTableWidget::forceValueChanged(int index) {
	forcevalue = index;
	updateTable();

	vector<double> tmpx;
	vector<double> tmpy;

	vector< vector<double> > tmpmedvectory;
	vector<double> tmpymed;
	vector<double> tmpymedq1;
	vector<double> tmpymedq3;
	vector<double> tmpymedmin;
	vector<double> tmpymedmax;

	vector<double> tmpsd;

	calibrationchartwidget->setLineParameters(0, calibrationa, calibrationb, tmpx, tmpy, tmpmedvectory, tmpymed, tmpymedq1, tmpymedq3, tmpymedmin, tmpymedmax, tmpsd);
}


void cMultipleDatasetsTableWidget::replicatesChanged(int index) {
	replicates = index;
	updateTable();

	vector<double> tmpx;
	vector<double> tmpy;

	vector< vector<double> > tmpmedvectory;
	vector<double> tmpymed;
	vector<double> tmpymedq1;
	vector<double> tmpymedq3;
	vector<double> tmpymedmin;
	vector<double> tmpymedmax;

	vector<double> tmpsd;

	calibrationchartwidget->setLineParameters(0, calibrationa, calibrationb, tmpx, tmpy, tmpmedvectory, tmpymed, tmpymedq1, tmpymedq3, tmpymedmin, tmpymedmax, tmpsd);
}


void cMultipleDatasetsTableWidget::calibrationSetButtonReleased() {
	calibrationa = calibrationspinboxa->value();
	calibrationb = calibrationspinboxb->value();
	updateTable();

	vector<double> tmpx;
	vector<double> tmpy;

	vector< vector<double> > tmpmedvectory;
	vector<double> tmpymed;
	vector<double> tmpymedq1;
	vector<double> tmpymedq3;
	vector<double> tmpymedmin;
	vector<double> tmpymedmax;

	vector<double> tmpsd;

	calibrationchartwidget->setLineParameters(0, calibrationa, calibrationb, tmpx, tmpy, tmpmedvectory, tmpymed, tmpymedq1, tmpymedq3, tmpymedmin, tmpymedmax, tmpsd);
}


void cMultipleDatasetsTableWidget::calibrationDefineButtonReleased() {
	definecalibrationwidget->show();
	definecalibrationwidget->activateWindow();
	if (definecalibrationwidget->isMinimized()) {
		definecalibrationwidget->showNormal();
	}
}


void cMultipleDatasetsTableWidget::calibrationViewButtonReleased() {
	calibrationchartwidget->switchToCalibrationCurve();

	calibrationchartwidget->show();
	calibrationchartwidget->activateWindow();
	if (calibrationchartwidget->isMinimized()) {
		calibrationchartwidget->showNormal();
	}
}


void cMultipleDatasetsTableWidget::metabolicViewButtonReleased() {
	calibrationchartwidget->switchToMetabolicCurve();

	calibrationchartwidget->show();
	calibrationchartwidget->activateWindow();
	if (calibrationchartwidget->isMinimized()) {
		calibrationchartwidget->showNormal();
	}
}


void cMultipleDatasetsTableWidget::calibrationCurveRedefined() {
	vector<int> usedvector;
	vector<QColor> colorsvector;
	vector<int> datatypes;
	vector<string> groupsvector;
	vector<double> concentrationsvector;
	vector<int> timesvector;
	vector<int> selectedionsvector;

	int equationtype;
	double manuala;
	double manualb;
	int eictype;
	int peakshapetype;
	vector<int> standardtypes;
	int forcevaluetype;
	int replicatestype;

	internaldilutionsvector.clear();
	internaladditionalmultipliersvector.clear();
	definecalibrationwidget->getData(usedvector, colorsvector, datatypes, groupsvector, concentrationsvector, internaldilutionsvector, internaladditionalmultipliersvector, timesvector, selectedionsvector, equationtype, manuala, manualb, eictype, peakshapetype, standardtypes, forcevaluetype, replicatestype);

	comboboxdatatype->blockSignals(true);
	comboboxpeakshape->blockSignals(true);
	for (auto& it : comboboxesstandard) {
		it->blockSignals(true);
	}
	comboboxforcevalue->blockSignals(true);
	comboboxreplicates->blockSignals(true);

	if (eictype == 0) {
		comboboxdatatype->setCurrentIndex(6);
		datatypeview = 6;
	}
	// eictype == 1
	else {
		comboboxdatatype->setCurrentIndex(4);
		datatypeview = 4;
	}

	comboboxpeakshape->setCurrentIndex(peakshapetype);
	peakshape = peakshapetype;
	
	for (int i = 0; i < internalstandardscount; i++) {
		comboboxesstandard[i]->setCurrentIndex(standardtypes[i]);
		standards[i] = standardtypes[i];
	}

	comboboxforcevalue->setCurrentIndex(forcevaluetype);
	forcevalue = forcevaluetype;

	comboboxreplicates->setCurrentIndex(replicatestype);
	replicates = replicatestype;

	comboboxdatatype->blockSignals(false);
	comboboxpeakshape->blockSignals(false);
	for (auto& it : comboboxesstandard) {
		it->blockSignals(false);
	}
	comboboxforcevalue->blockSignals(false);
	comboboxreplicates->blockSignals(false);

	int selectedions = 0;
	for (int i = 0; i < selectedionsvector.size(); i++) {
		if (selectedionsvector[i]) {
			selectedions++;
		}
	}

	if (selectedions == 0) {
		return;
	}

	int numberofdatasets = listoftheoreticalspectra->size();

	vector< vector<double> > rtimes;
	vector<int> rtimeunits;

	int sizei, sizej;

	sizei = listoftheoreticalspectra->size();
	rtimes.resize(sizei);
	rtimeunits.resize(sizei);
	for (int i = 0; i < sizei; i++) {
		sizej = listoftheoreticalspectra->size(i);
		rtimes[i].resize(sizej);
		for (int j = 0; j < sizej; j++) {
			rtimes[i][j] = listoftheoreticalspectra->get(i, j).getExperimentalSpectrum().getRetentionTime();

			if (j == 0) {
				rtimeunits[i] = listoftheoreticalspectra->get(i, j).getExperimentalSpectrum().getRetentionTimeUnit();
			}
		}
	}

	double value;

	cPeaksList eicchromatogram;
	vector<double> nys;
	vector<double> sigmas;
	vector<double> as;
	vector<double> bases;
	vector<double> taus;

	double maxheight;
	int tmpsize;
	bool badhit;
	bool maybegood;

	bool fronting = false;
	if (peakshape == 2) {
		fronting = true;
	}

	map<long long, double> calibrationareas;
	multimap<long long, double> calibrationsubareas;
	map<long long, int> calibrationcounts;
	map<long long, QColor> calibrationcolors;

	long long c;

	map<string, double> dataareas;
	multimap<string, double> datasubareas;
	map<string, int> datacounts;
	map<string, QColor> datacolors;
	map<string, double> datadilutions;
	map<string, double> dataadditionalmultipliers;
	map<string, int> datatimes;

	double stdarea;
	bool stdvalid;
	double cumarea;

	vector<double> ionarea;

	int ksize = (int)identifieditems.size();

	vector< map<string, double> > iondataareas;
	iondataareas.resize(ksize);

	vector< multimap<string, double> > iondatasubareas;
	iondatasubareas.resize(ksize);

	vector< map<string, int> > iondatacounts;
	iondatacounts.resize(ksize);

	int k;
	string g;

	size_t maxsizereducedg = 0;
	string tmps;

	for (size_t i = 0; i < timesvector.size(); i++) {
		if (usedvector[i] == 0) {
			continue;
		}

		tmps = to_string(timesvector[i]);
		if (tmps.size() > maxsizereducedg) {
			maxsizereducedg = tmps.size();
		}
	}
	
	for (int i = systemcolumns; i < numberofdatasets + systemcolumns; i++) {

		if (usedvector[i - systemcolumns] == 0) {
			continue;
		}

		stdarea = 0;
		stdvalid = true;
		cumarea = 0;

		k = 0;

		ionarea.clear();
		ionarea.resize(identifieditems.size(), 0);

		for (auto& it : identifieditems) {
			
			value = 0;
			badhit = false;
			maybegood = false;
			if (it.second.count(i - systemcolumns) > 0) {
				
				switch (datatypeview) {
					case 3:
					case 4:
						getEICFromMultiMap(i - systemcolumns, identifieditemswithmultimap[it.first], eicchromatogram, false);

						calculateGaussianParameters(eicchromatogram, rtimes[i - systemcolumns], rtimeunits[i - systemcolumns], true, true, nys, sigmas, as);

						if (peakshape > 0) {
							calculateExponentialParameters(eicchromatogram, rtimes[i - systemcolumns], rtimeunits[i - systemcolumns], true, true, fronting, 1.0, bases, taus);
						}

						maxheight = 0;
						tmpsize = eicchromatogram.size();
						for (int j = 0; j < tmpsize; j++) {
							if (eicchromatogram[j].absoluteintensity > maxheight) {
								maxheight = eicchromatogram[j].absoluteintensity;
							}
						}

						tmpsize = (int)nys.size();
						for (int j = 0; j < tmpsize; j++) {
							if (as[j] > 2 * maxheight) {
								nys[j] = 0;
								sigmas[j] = 0;
								as[j] = 0;
								badhit = true;
							}
							else {
								if (forcevalue) {
									maybegood = true;
								}
							}
						}

						if (peakshape == 0) {
							value = getGaussianAreas(sigmas, as);
						}
						else {
							value = getExponentiallyModifiedGaussianAreas(nys, as, nys, sigmas, taus, fronting);
							if (value == 0) {
								badhit = true;
							}
						}

						if (badhit && !maybegood) {
							value = -1;
						}
						break;
					case 0:
					case 1:
					case 2:
					case 5:
					case 6:
					case 7:
						getEICFromMultiMap(i - systemcolumns, identifieditemswithmultimap[it.first], eicchromatogram, true);
						calculateGaussianParameters(eicchromatogram, rtimes[i - systemcolumns], rtimeunits[i - systemcolumns], true, true, nys, sigmas, as);

						if (peakshape > 0) {
							calculateExponentialParameters(eicchromatogram, rtimes[i - systemcolumns], rtimeunits[i - systemcolumns], true, true, fronting, 1.0, bases, taus);
						}

						maxheight = 0;
						tmpsize = eicchromatogram.size();
						for (int j = 0; j < tmpsize; j++) {
							if (eicchromatogram[j].absoluteintensity > maxheight) {
								maxheight = eicchromatogram[j].absoluteintensity;
							}
						}

						tmpsize = (int)nys.size();
						for (int j = 0; j < tmpsize; j++) {
							if (as[j] > 2 * maxheight) {
								nys[j] = 0;
								sigmas[j] = 0;
								as[j] = 0;
								badhit = true;
							}
							else {
								if (forcevalue) {
									maybegood = true;
								}
							}
						}

						if (peakshape == 0) {
							value = getGaussianAreas(sigmas, as);
						}
						else {
							value = getExponentiallyModifiedGaussianAreas(nys, as, nys, sigmas, taus, fronting);
							if (value == 0) {
								badhit = true;
							}
						}

						if (badhit && !maybegood) {
							value = -1;
						}
						break;
					default:
						break;
				}

			}

			if (stdvalid) {
				for (size_t j = 0; j < standards.size(); j++) {
					if ((standards[j] > 0) && (standards[j] - 1 == k)) {
						if (value < 0) {
							stdvalid = false;
						}
					}
				}
			}

			if (value < 0) {
				value = 0;
			}

			for (size_t j = 0; j < standards.size(); j++) {
				if ((standards[j] > 0) && (standards[j] - 1 == k)) {
					stdarea += value;
				}
			}

			if (selectedionsvector[k]) {
				cumarea += value;
			}

			ionarea[k] = value;

			k++;

		}

		if (datatypes[i - systemcolumns] == 0) {

			g = groupsvector[i - systemcolumns];

			if (dataareas.count(g) == 0) {
				if (stdvalid && (stdarea > 0)) {
					dataareas[g] = cumarea / stdarea;
				}
				else {
					dataareas[g] = cumarea;
				}
			}
			else {
				if (stdvalid && (stdarea > 0)) {
					dataareas[g] += cumarea / stdarea;
				}
				else {
					dataareas[g] += cumarea;
				}
			}

			if (stdvalid && (stdarea > 0)) {
				datasubareas.insert(pair<string, double>(g, cumarea / stdarea));
			}
			else {
				datasubareas.insert(pair<string, double>(g, cumarea));
			}

			if (cumarea > 0) {
				if (datacounts.count(g) == 0) {
					datacounts[g] = 1;
				}
				else {
					datacounts[g] += 1;
				}
			}
			else {
				if (datacounts.count(g) == 0) {
					datacounts[g] = 0;
				}
			}

			if (datacolors.count(g) == 0) {
				datacolors[g] = colorsvector[i - systemcolumns];
			}

			if (datadilutions.count(g) == 0) {
				datadilutions[g] = internaldilutionsvector[i - systemcolumns];
			}

			if (dataadditionalmultipliers.count(g) == 0) {
				dataadditionalmultipliers[g] = internaladditionalmultipliersvector[i - systemcolumns];
			}

			if (datatimes.count(g) == 0) {
				datatimes[g] = timesvector[i - systemcolumns];
			}

			if (replicates) {
				g = to_string(timesvector[i - systemcolumns]);
				g.insert(g.begin(), maxsizereducedg - g.size(), '0');
			}
			
			for (int k = 0; k < ksize; k++) {

				if (iondataareas[k].count(g) == 0) {
					if (stdvalid && (stdarea > 0)) {
						iondataareas[k][g] = ionarea[k] / stdarea;
					}
					else {
						iondataareas[k][g] = ionarea[k];
					}
				}
				else {
					if (stdvalid && (stdarea > 0)) {
						iondataareas[k][g] += ionarea[k] / stdarea;
					}
					else {
						iondataareas[k][g] += ionarea[k];
					}
				}

				if (stdvalid && (stdarea > 0)) {
					iondatasubareas[k].insert(pair<string, double>(g, ionarea[k] / stdarea));
				}
				else {
					iondatasubareas[k].insert(pair<string, double>(g, ionarea[k]));
				}

				if (ionarea[k] > 0) {
					if (iondatacounts[k].count(g) == 0) {
						iondatacounts[k][g] = 1;
					}
					else {
						iondatacounts[k][g] += 1;
					}
				}
				else {
					if (iondatacounts[k].count(g) == 0) {
						iondatacounts[k][g] = 0;
					}
				}

			}

		}
		else {

			c = (long long)(concentrationsvector[i - systemcolumns] * 1000.0);

			if (calibrationareas.count(c) == 0) {
				if (stdvalid && (stdarea > 0)) {
					calibrationareas[c] = cumarea / stdarea;
				}
				else {
					calibrationareas[c] = cumarea;
				}
			}
			else {
				if (stdvalid && (stdarea > 0)) {
					calibrationareas[c] += cumarea / stdarea;
				}
				else {
					calibrationareas[c] += cumarea;
				}
			}

			if (stdvalid && (stdarea > 0)) {
				calibrationsubareas.insert(pair<long long, double>(c, cumarea / stdarea));
			}
			else {
				calibrationsubareas.insert(pair<long long, double>(c, cumarea));
			}

			if (cumarea > 0) {
				if (calibrationcounts.count(c) == 0) {
					calibrationcounts[c] = 1;
				}
				else {
					calibrationcounts[c] += 1;
				}
			}
			else {
				if (calibrationcounts.count(c) == 0) {
					calibrationcounts[c] = 0;
				}
			}

			if (calibrationcolors.count(c) == 0) {
				calibrationcolors[c] = colorsvector[i - systemcolumns];
			}

		}

	}

	double xvalue, yvalue, dev;
	double xvalueq1, xvalueq3, xvaluemin, xvaluemax;
	double yvalueq1, yvalueq3, yvaluemin, yvaluemax;
	double avg;

	vector<double> calibrationxvalues;
	vector<double> calibrationyvalues;
	vector<double> calibrationsd;
	vector<QColor> calibrationcolorsvalues;
	vector<int> averagedcalibration;

	vector< vector<double> > calibrationmedvectory;

	vector<double> calibrationymedian;
	vector<double> calibrationymedianq1;
	vector<double> calibrationymedianq3;
	vector<double> calibrationymedianmin;
	vector<double> calibrationymedianmax;
	vector<double> med;
	vector<double> tmpmed;

	//calibrationxvalues.push_back(0);
	//calibrationyvalues.push_back(0);

	for (auto& it : calibrationareas) {
		xvalue = (double)it.first / 1000.0;
		calibrationxvalues.push_back(xvalue);
		
		if (calibrationcounts[it.first] > 0) {
			yvalue = it.second / (double)(calibrationcounts[it.first]);
			calibrationyvalues.push_back(yvalue);
		}
		else {
			yvalue = 0;
			calibrationyvalues.push_back(0);
		}

		if (calibrationcounts[it.first] > 1) {
			avg = 0;
			auto range = calibrationsubareas.equal_range(it.first);
			for (auto it2 = range.first; it2 != range.second; ++it2) {
				avg += it2->second;
			}

			avg /= (double)(calibrationcounts[it.first]);

			dev = 0;
			for (auto it2 = range.first; it2 != range.second; ++it2) {
				if (it2->second > 0) {
					dev += (it2->second - avg) * (it2->second - avg);
				}
			}

			dev /= (double)(calibrationcounts[it.first] - 1);
			dev = sqrt(dev);

			calibrationsd.push_back(dev);
		}
		else {
			calibrationsd.push_back(0);
		}

		if (calibrationcounts[it.first] > 0) {
			med.clear();
			auto range = calibrationsubareas.equal_range(it.first);
			for (auto it2 = range.first; it2 != range.second; ++it2) {
				med.push_back(it2->second);
			}

			calibrationmedvectory.push_back(med);

			yvalue = median(med);
			calibrationymedian.push_back(yvalue);

			tmpmed.clear();
			for (size_t i = 0; i < med.size() / 2; i++) {
				tmpmed.push_back(med[i]);
			}
			calibrationymedianq1.push_back(median(tmpmed));

			tmpmed.clear();
			// ceiling
			for (size_t i = med.size() / 2 + (med.size() % 2 != 0); i < med.size(); i++) {
				tmpmed.push_back(med[i]);
			}
			calibrationymedianq3.push_back(median(tmpmed));

			calibrationymedianmin.push_back(med[0]);
			calibrationymedianmax.push_back(med[med.size() - 1]);
		}
		else {
			vector<double> emptyvec;
			calibrationmedvectory.push_back(emptyvec);

			yvalue = 0;
			calibrationymedian.push_back(0);
			calibrationymedianq1.push_back(0);
			calibrationymedianq3.push_back(0);
			calibrationymedianmin.push_back(0);
			calibrationymedianmax.push_back(0);
		}

		calibrationcolorsvalues.push_back(calibrationcolors[it.first]);
		averagedcalibration.push_back(calibrationcounts[it.first]);
	}

	double a = 1;
	double b = 0;

	if (equationtype == 0) {
		calculateLineParameterA(calibrationxvalues, calibrationyvalues, a);
	}

	if (equationtype == 1) {
		calculateLineParameters(calibrationxvalues, calibrationyvalues, a, b);
		//calculateLineParametersWithIterations(xvalues, yvalues, 10, a, b);
	}

	if (equationtype == 2) {
		a = manuala;
		b = manualb;
	}

	calibrationspinboxa->setValue(a);
	calibrationspinboxb->setValue(b);

	calibrationsetbutton->click();

	// fix xvalues and yvalues
	calibrationchartwidget->setLineParameters(equationtype, a, b, calibrationxvalues, calibrationyvalues, calibrationmedvectory, calibrationymedian, calibrationymedianq1, calibrationymedianq3, calibrationymedianmin, calibrationymedianmax, calibrationsd);

	vector<double> dataxvalues;
	vector<double> datayvalues;
	vector<double> dataxsd;
	vector<double> dataysd;
	vector<string> datagroups;
	vector<QColor> datacolorvalues;
	vector<double> datadilutionvalues;
	vector<double> dataadditionalmultipliervalues;
	vector<int> datatimevalues;
	vector<int> averageddatasets;
	double xsd;

	vector< vector<double> > datamedvectorx;
	vector< vector<double> > datamedvectory;

	vector<double> dataxmedian;
	vector<double> dataxmedianq1;
	vector<double> dataxmedianq3;
	vector<double> dataxmedianmin;
	vector<double> dataxmedianmax;

	vector<double> dataymedian;
	vector<double> dataymedianq1;
	vector<double> dataymedianq3;
	vector<double> dataymedianmin;
	vector<double> dataymedianmax;

	vector< vector<double> > iondatayvalues;
	iondatayvalues.resize(ksize);

	vector< vector<double> > iondataysd;
	iondataysd.resize(ksize);

	for (auto& it : dataareas) {
		if (datacounts[it.first] > 0) {
			yvalue = it.second / (double)(datacounts[it.first]);
			datayvalues.push_back(yvalue);
		}
		else {
			yvalue = 0;
			datayvalues.push_back(0);
		}

		xvalue = getXValueFromEquation(yvalue, a, b);
		xvalue *= datadilutions[it.first];
		xvalue *= dataadditionalmultipliers[it.first];
		dataxvalues.push_back(xvalue);

		if (datacounts[it.first] > 1) {
			avg = 0;

			auto range = datasubareas.equal_range(it.first);
			for (auto it2 = range.first; it2 != range.second; ++it2) {
				avg += it2->second;
			}

			avg /= (double)(datacounts[it.first]);

			dev = 0;
			for (auto it2 = range.first; it2 != range.second; ++it2) {
				if (it2->second > 0) {
					dev += (it2->second - avg) * (it2->second - avg);
				}
			}

			dev /= (double)(datacounts[it.first] - 1);
			dev = sqrt(dev);

			dataysd.push_back(dev);
		}
		else {
			dataysd.push_back(0);
		}

		xsd = 0;
		if (a != 0) {
			xsd = (dataysd.back() - b) / a;
		}
		xsd *= datadilutions[it.first];
		xsd *= dataadditionalmultipliers[it.first];
		dataxsd.push_back(xsd);

		if (datacounts[it.first] > 0) {
			med.clear();
			auto range = datasubareas.equal_range(it.first);
			for (auto it2 = range.first; it2 != range.second; ++it2) {
				med.push_back(it2->second);
			}

			datamedvectory.push_back(med);

			yvalue = median(med);
			dataymedian.push_back(yvalue);

			tmpmed.clear();
			for (size_t i = 0; i < med.size() / 2; i++) {
				tmpmed.push_back(med[i]);
			}
			yvalueq1 = median(tmpmed);
			dataymedianq1.push_back(yvalueq1);

			tmpmed.clear();
			// ceiling
			for (size_t i = med.size() / 2 + (med.size() % 2 != 0); i < med.size(); i++) {
				tmpmed.push_back(med[i]);
			}
			yvalueq3 = median(tmpmed);
			dataymedianq3.push_back(yvalueq3);

			yvaluemin = med[0];
			dataymedianmin.push_back(yvaluemin);

			yvaluemax = med[med.size() - 1];
			dataymedianmax.push_back(yvaluemax);
		}
		else {
			vector<double> emptyvec;
			datamedvectory.push_back(emptyvec);

			yvalue = 0;
			dataymedian.push_back(0);
			dataymedianq1.push_back(0);
			dataymedianq3.push_back(0);
			dataymedianmin.push_back(0);
			dataymedianmax.push_back(0);
		}

		med.clear();
		for (size_t i = 0; i < datamedvectory.back().size(); i++) {
			xvalue = getXValueFromEquation(datamedvectory.back()[i], a, b);
			xvalue *= datadilutions[it.first];
			xvalue *= dataadditionalmultipliers[it.first];
			med.push_back(xvalue);
		}
		datamedvectorx.push_back(med);

		xvalue = getXValueFromEquation(yvalue, a, b);
		xvalue *= datadilutions[it.first];
		xvalue *= dataadditionalmultipliers[it.first];
		dataxmedian.push_back(xvalue);

		xvalueq1 = getXValueFromEquation(yvalueq1, a, b);
		xvalueq1 *= datadilutions[it.first];
		xvalueq1 *= dataadditionalmultipliers[it.first];
		dataxmedianq1.push_back(xvalueq1);

		xvalueq3 = getXValueFromEquation(yvalueq3, a, b);
		xvalueq3 *= datadilutions[it.first];
		xvalueq3 *= dataadditionalmultipliers[it.first];
		dataxmedianq3.push_back(xvalueq3);

		xvaluemin = getXValueFromEquation(yvaluemin, a, b);
		xvaluemin *= datadilutions[it.first];
		xvaluemin *= dataadditionalmultipliers[it.first];
		dataxmedianmin.push_back(xvaluemin);

		xvaluemax = getXValueFromEquation(yvaluemax, a, b);
		xvaluemax *= datadilutions[it.first];
		xvaluemax *= dataadditionalmultipliers[it.first];
		dataxmedianmax.push_back(xvaluemax);

		datagroups.push_back(it.first);
		datacolorvalues.push_back(datacolors[it.first]);
		datadilutionvalues.push_back(datadilutions[it.first]);
		dataadditionalmultipliervalues.push_back(dataadditionalmultipliers[it.first]);
		datatimevalues.push_back(datatimes[it.first]);
		averageddatasets.push_back(datacounts[it.first]);
	}

	int cnt, msize;

	for (int k = 0; k < ksize; k++) {

		for (auto& it : iondataareas[k]) {
			if (iondatacounts[k][it.first] > 0) {
				yvalue = it.second / (double)(iondatacounts[k][it.first]);
				iondatayvalues[k].push_back(yvalue);
			}
			else {
				yvalue = 0;
				iondatayvalues[k].push_back(0);
			}

			if (iondatacounts[k][it.first] > 1) {
				avg = 0;
				auto range = iondatasubareas[k].equal_range(it.first);
				for (auto it2 = range.first; it2 != range.second; ++it2) {
					avg += it2->second;
				}

				avg /= (double)(iondatacounts[k][it.first]);

				dev = 0;
				for (auto it2 = range.first; it2 != range.second; ++it2) {
					if (it2->second > 0) {
						dev += (it2->second - avg) * (it2->second - avg);
					}
				}

				dev /= (double)(iondatacounts[k][it.first] - 1);
				dev = sqrt(dev);

				iondataysd[k].push_back(dev);
			}
			else {
				iondataysd[k].push_back(0);
			}

		}

		msize = (int)iondatayvalues[k].size();

		avg = 0;
		cnt = 0;
		if (msize > 0) {
			for (int m = 0; m < msize; m++) {
				if (iondatayvalues[k][m] > 0) {
					avg += iondataysd[k][m] / iondatayvalues[k][m] * 100.0;
					cnt++;
				}
			}
			if (cnt > 0) {
				avg /= (double)cnt;
			}
			else {
				avg = -1;
			}
		}

		if (cnt > 0) {
			//databasemodel->item(k, systemcolumns - 2)->setData(QVariant::fromValue(cropPrecisionToSixDecimalsByteArray(avg)), Qt::DisplayRole);
			databasemodel->item(k, systemcolumns - 1)->setData(QVariant::fromValue(cnt), Qt::DisplayRole);
		}
		else {
			//databasemodel->item(k, systemcolumns - 2)->setText("N/A");
			databasemodel->item(k, systemcolumns - 1)->setData(QVariant::fromValue(0), Qt::DisplayRole);
		}

	}

	string currentionselection;

	k = 0;

	for (auto& it : identifieditems) {

		if ((k < databasemodel->rowCount()) && selectedionsvector[k]) {

			if (currentionselection.size() > 0) {
				currentionselection += " and\n";
			}

			if (parameters->mode == dereplication) {
				currentionselection += "m/z ";
				currentionselection += databasemodel->item(k, 3)->text().toStdString();
				currentionselection += ", ";
				currentionselection += databasemodel->item(k, 0)->text().toStdString();
				currentionselection += ", ";
				currentionselection += databasemodel->item(k, 1)->text().toStdString();
				currentionselection += ", ";
				currentionselection += databasemodel->item(k, 2)->text().toStdString();
			}
			else {
				currentionselection += "m/z ";
				currentionselection += databasemodel->item(k, 2)->text().toStdString();
				currentionselection += ", ";
				currentionselection += databasemodel->item(k, 0)->text().toStdString();
				currentionselection += ", ";
				currentionselection += databasemodel->item(k, 1)->text().toStdString();
			}

		}

		k++;
	}

	if (replicates) {
		set<string> reducedgroups;

		multimap<string, double> reduceddataxvalues;
		multimap<string, double> reduceddatayvalues;
		multimap<string, int> reducedaverageddatasets;
		multimap<string, double> reduceddatadilutionvalues;
		multimap<string, double> reduceddataadditionalmultipliervalues;
		multimap<string, int> reduceddatatimevalues;

		for (size_t i = 0; i < datatimevalues.size(); i++) {
			tmps = to_string(datatimevalues[i]);
			tmps.insert(tmps.begin(), maxsizereducedg - tmps.size(), '0');

			reducedgroups.insert(tmps);

			reduceddataxvalues.insert(make_pair(tmps, dataxvalues[i]));
			reduceddatayvalues.insert(make_pair(tmps, datayvalues[i]));
			reducedaverageddatasets.insert(make_pair(tmps, averageddatasets[i]));
			reduceddatadilutionvalues.insert(make_pair(tmps, datadilutionvalues[i]));
			reduceddataadditionalmultipliervalues.insert(make_pair(tmps, dataadditionalmultipliervalues[i]));
			reduceddatatimevalues.insert(make_pair(tmps, datatimevalues[i]));
		}

		vector<string> tmpdatagroups;
		for (auto& it : reducedgroups) {
			tmpdatagroups.push_back(it);
		}

		vector<double> tmpdataxvalues;
		tmpdataxvalues.resize(tmpdatagroups.size(), 0);

		dataxsd.clear();
		
		for (size_t i = 0; i < tmpdatagroups.size(); i++) {
			cnt = 0;
			auto range = reduceddataxvalues.equal_range(tmpdatagroups[i]);
			for (auto it2 = range.first; it2 != range.second; it2++) {
				tmpdataxvalues[i] += it2->second;
				cnt++;
			}
			if (cnt > 0) {
				tmpdataxvalues[i] /= (double)cnt;
			}
			dev = 0;
			if ((cnt > 1) && (tmpdataxvalues[i] > 0)) {
				for (auto it2 = range.first; it2 != range.second; it2++) {
					if (it2->second > 0) {
						dev += (it2->second - tmpdataxvalues[i]) * (it2->second - tmpdataxvalues[i]);
					}
				}
				dev /= (double)(cnt - 1);
				dev = sqrt(dev);
				dataxsd.push_back(dev);
			}
			else {
				dataxsd.push_back(0);
			}
		}

		vector<double> tmpdatayvalues;
		tmpdatayvalues.resize(tmpdatagroups.size(), 0);

		dataysd.clear();

		for (size_t i = 0; i < tmpdatagroups.size(); i++) {
			cnt = 0;
			auto range = reduceddatayvalues.equal_range(tmpdatagroups[i]);
			for (auto it2 = range.first; it2 != range.second; it2++) {
				tmpdatayvalues[i] += it2->second;
				cnt++;
			}
			if (cnt > 0) {
				tmpdatayvalues[i] /= (double)cnt;
			}
			dev = 0;
			if ((cnt > 1) && (tmpdatayvalues[i] > 0)) {
				for (auto it2 = range.first; it2 != range.second; it2++) {
					if (it2->second > 0) {
						dev += (it2->second - tmpdatayvalues[i]) * (it2->second - tmpdatayvalues[i]);
					}
				}
				dev /= (double)(cnt - 1);
				dev = sqrt(dev);
				dataysd.push_back(dev);
			}
			else {
				dataysd.push_back(0);
			}
		}

		vector<int> tmpaverageddatasets;
		tmpaverageddatasets.resize(tmpdatagroups.size(), 0);

		for (size_t i = 0; i < tmpdatagroups.size(); i++) {
			auto range = reducedaverageddatasets.equal_range(tmpdatagroups[i]);
			for (auto it2 = range.first; it2 != range.second; it2++) {
				tmpaverageddatasets[i] += it2->second;
			}
		}

		double olddval;
		vector<double> tmpdatadilutionvalues;
		tmpdatadilutionvalues.resize(tmpdatagroups.size(), 0);

		for (size_t i = 0; i < tmpdatagroups.size(); i++) {
			auto range = reduceddatadilutionvalues.equal_range(tmpdatagroups[i]);
			olddval = -1;

			for (auto it2 = range.first; it2 != range.second; it2++) {
				tmpdatadilutionvalues[i] = it2->second;

				if (olddval != -1) {
					if (olddval != it2->second) {
						tmpdatadilutionvalues[i] = -1;
					}
				}

				olddval = it2->second;
			}
		}

		vector<double> tmpdataadditionalmultipliervalues;
		tmpdataadditionalmultipliervalues.resize(tmpdatagroups.size(), 0);

		for (size_t i = 0; i < tmpdatagroups.size(); i++) {
			auto range = reduceddataadditionalmultipliervalues.equal_range(tmpdatagroups[i]);
			olddval = -1;

			for (auto it2 = range.first; it2 != range.second; it2++) {
				tmpdataadditionalmultipliervalues[i] = it2->second;

				if (olddval != -1) {
					if (olddval != it2->second) {
						tmpdataadditionalmultipliervalues[i] = -1;
					}
				}

				olddval = it2->second;
			}
		}

		int oldival;
		vector<int> tmpdatatimevalues;
		tmpdatatimevalues.resize(tmpdatagroups.size(), 0);

		for (size_t i = 0; i < tmpdatagroups.size(); i++) {
			auto range = reduceddatatimevalues.equal_range(tmpdatagroups[i]);
			oldival = -1;

			for (auto it2 = range.first; it2 != range.second; it2++) {
				tmpdatatimevalues[i] = it2->second;

				if (oldival != -1) {
					if (oldival != it2->second) {
						tmpdatatimevalues[i] = -1;
					}
				}

				oldival = it2->second;
			}
		}

		vector<QColor> tmpdatacolorvalues;
		if (datacolorvalues.size() > 0) {
			tmpdatacolorvalues.resize(tmpdatagroups.size(), datacolorvalues[0]);
		}
		datacolorvalues = tmpdatacolorvalues;

		datamedvectorx.clear();
		datamedvectorx.resize(tmpdatagroups.size());

		dataxmedian.clear();
		dataxmedianq1.clear();
		dataxmedianq3.clear();
		dataxmedianmin.clear();
		dataxmedianmax.clear();

		for (size_t i = 0; i < tmpdatagroups.size(); i++) {
			auto range = reduceddataxvalues.equal_range(tmpdatagroups[i]);
			for (auto it2 = range.first; it2 != range.second; it2++) {
				datamedvectorx[i].push_back(it2->second);
			}

			if (datamedvectorx[i].size() > 0) {
				xvalue = median(datamedvectorx[i]);
				dataxmedian.push_back(xvalue);

				tmpmed.clear();
				for (size_t j = 0; j < datamedvectorx[i].size() / 2; j++) {
					tmpmed.push_back(datamedvectorx[i][j]);
				}
				xvalueq1 = median(tmpmed);
				dataxmedianq1.push_back(xvalueq1);

				tmpmed.clear();
				// ceiling
				for (size_t j = datamedvectorx[i].size() / 2 + (datamedvectorx[i].size() % 2 != 0); j < datamedvectorx[i].size(); j++) {
					tmpmed.push_back(datamedvectorx[i][j]);
				}
				xvalueq3 = median(tmpmed);
				dataxmedianq3.push_back(xvalueq3);

				xvaluemin = datamedvectorx[i][0];
				dataxmedianmin.push_back(xvaluemin);

				xvaluemax = datamedvectorx[i][datamedvectorx[i].size() - 1];
				dataxmedianmax.push_back(xvaluemax);
			}
			else {
				dataxmedian.push_back(0);
				dataxmedianq1.push_back(0);
				dataxmedianq3.push_back(0);
				dataxmedianmin.push_back(0);
				dataxmedianmax.push_back(0);
			}
		}

		datamedvectory.clear();
		datamedvectory.resize(tmpdatagroups.size());

		dataymedian.clear();
		dataymedianq1.clear();
		dataymedianq3.clear();
		dataymedianmin.clear();
		dataymedianmax.clear();

		for (size_t i = 0; i < tmpdatagroups.size(); i++) {
			auto range = reduceddatayvalues.equal_range(tmpdatagroups[i]);
			for (auto it2 = range.first; it2 != range.second; it2++) {
				datamedvectory[i].push_back(it2->second);
			}

			if (datamedvectory[i].size() > 0) {
				yvalue = median(datamedvectory[i]);
				dataymedian.push_back(yvalue);

				tmpmed.clear();
				for (size_t j = 0; j < datamedvectory[i].size() / 2; j++) {
					tmpmed.push_back(datamedvectory[i][j]);
				}
				yvalueq1 = median(tmpmed);
				dataymedianq1.push_back(yvalueq1);

				tmpmed.clear();
				// ceiling
				for (size_t j = datamedvectory[i].size() / 2 + (datamedvectory[i].size() % 2 != 0); j < datamedvectory[i].size(); j++) {
					tmpmed.push_back(datamedvectory[i][j]);
				}
				yvalueq3 = median(tmpmed);
				dataymedianq3.push_back(yvalueq3);

				yvaluemin = datamedvectory[i][0];
				dataymedianmin.push_back(yvaluemin);

				yvaluemax = datamedvectory[i][datamedvectory[i].size() - 1];
				dataymedianmax.push_back(yvaluemax);
			}
			else {
				dataymedian.push_back(0);
				dataymedianq1.push_back(0);
				dataymedianq3.push_back(0);
				dataymedianmin.push_back(0);
				dataymedianmax.push_back(0);
			}
		}
				
		datagroups = tmpdatagroups;

		dataxvalues = tmpdataxvalues;
		datayvalues = tmpdatayvalues;

		averageddatasets = tmpaverageddatasets;

		datadilutionvalues = tmpdatadilutionvalues;

		dataadditionalmultipliervalues = tmpdataadditionalmultipliervalues;

		datatimevalues = tmpdatatimevalues;
	
		calibrationchartwidget->setData(calibrationcolorsvalues, dataxvalues, datayvalues, datamedvectorx, datamedvectory, dataxmedian, dataxmedianq1, dataxmedianq3, dataxmedianmin, dataxmedianmax, dataymedian, dataymedianq1, dataymedianq3, dataymedianmin, dataymedianmax, dataxsd, dataysd, datagroups, datacolorvalues, datatimevalues, currentionselection);
		calibrationchartwidget->createTable(a, b, calibrationxvalues, calibrationyvalues, calibrationymedian, calibrationsd, calibrationcolorsvalues, datagroups, dataxvalues, datayvalues, dataxmedian, dataymedian, dataxsd, dataysd, datacolorvalues, datadilutionvalues, dataadditionalmultipliervalues, datatimevalues, averagedcalibration, averageddatasets);
	}
	else {
		calibrationchartwidget->setData(calibrationcolorsvalues, dataxvalues, datayvalues, datamedvectorx, datamedvectory, dataxmedian, dataxmedianq1, dataxmedianq3, dataxmedianmin, dataxmedianmax, dataymedian, dataymedianq1, dataymedianq3, dataymedianmin, dataymedianmax, dataxsd, dataysd, datagroups, datacolorvalues, datatimevalues, currentionselection);
		calibrationchartwidget->createTable(a, b, calibrationxvalues, calibrationyvalues, calibrationymedian, calibrationsd, calibrationcolorsvalues, datagroups, dataxvalues, datayvalues, dataxmedian, dataymedian, dataxsd, dataysd, datacolorvalues, datadilutionvalues, dataadditionalmultipliervalues, datatimevalues, averagedcalibration, averageddatasets);
	}
}


void cMultipleDatasetsTableWidget::showHTMLDocumentation() {
	#if OS_TYPE == WIN
		QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo("docs/html/annotatedfeatures.html").absoluteFilePath()));
	#else
		QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(installdir + "docs/html/annotatedfeatures.html").absoluteFilePath()));
	#endif
}


void cMultipleDatasetsTableWidget::rowClicked(const QModelIndex& item) {
	if (!parameters || (systemcolumns == 0)) {
		return;
	}

	int row = proxymodel->mapToSource(item).row();
	int column = proxymodel->mapToSource(item).column();

	if (database->selectionModel()->selectedIndexes().count() > 0) {
		database->selectionModel()->select(item, QItemSelectionModel::ClearAndSelect);
	}

	int datasetid;
	int spectrumid;
	int peakid;

	string clickedcompound;
	if (parameters->mode == dereplication) {
		clickedcompound = databasemodel->item(row, 0)->text().toStdString();
		clickedcompound += "\t";
		clickedcompound += databasemodel->item(row, 1)->text().toStdString();
		clickedcompound += "\t";
		clickedcompound += databasemodel->item(row, 2)->text().toStdString();
		clickedcompound += "\t";
	}
	else {
		clickedcompound = databasemodel->item(row, 1)->text().toStdString();
		clickedcompound += "\t";
		clickedcompound += databasemodel->item(row, 0)->text().toStdString();
		clickedcompound += "\t";
	}

	if (column < systemcolumns) {
		string url = "https://pubchem.ncbi.nlm.nih.gov/#query=";
		
		if ((parameters->mode == dereplication) && (column == 0)) {
			if (identifieditems.count(clickedcompound) > 0) {
				datasetid = identifieditems[clickedcompound].begin()->first;
				spectrumid = identifieditems[clickedcompound].begin()->second.first;
				peakid = identifieditems[clickedcompound].begin()->second.second;

				string stmp = parameters->sequencedatabase[listoftheoreticalspectra->get(datasetid, spectrumid)[peakid].compoundid].getNameWithReferenceAsHTMLString();
				size_t pos = stmp.find('\"');
				if (pos + 1 != string::npos) {
					stmp = stmp.substr(pos + 1);
					pos = stmp.rfind('\"');
					if (pos != string::npos) {
						stmp = stmp.substr(0, pos);

						// crop RT info
						pos = stmp.rfind('@');
						if (pos != string::npos) {
							stmp = stmp.substr(0, pos);
						}

						QDesktopServices::openUrl(QUrl(stmp.c_str()));
					}
				}
			}
		}

		if ((parameters->mode == dereplication) && ((column == 2) || (column == 4))) {
			url += databasemodel->item(row, 2)->text().toStdString();
			QDesktopServices::openUrl(QUrl(url.c_str()));
		}

		if ((parameters->mode == compoundsearch) && ((column == 1) || (column == 3))) {
			url += databasemodel->item(row, 1)->text().toStdString();
			QDesktopServices::openUrl(QUrl(url.c_str()));
		}

		if ((parameters->mode == dereplication) && ((column == 9) /* || (column == 10) */)) {
			if (!databasemodel->item(row, 9)->text().toStdString().empty()) {
				definecalibrationwidget->showMetabolicCurve(row);
			}
		}

		if ((parameters->mode == compoundsearch) && ((column == 8) /* || (column == 9) */)) {
			if (!databasemodel->item(row, 8)->text().toStdString().empty()) {
				definecalibrationwidget->showMetabolicCurve(row);
			}
		}

		return;
	}

	column -= systemcolumns;

	if (identifieditems.count(clickedcompound) > 0) {
		if (identifieditems[clickedcompound].count(column) > 0) {
			spectrumid = identifieditems[clickedcompound][column].first;
			peakid = identifieditems[clickedcompound][column].second;

			if (parameters->mode == dereplication) {
				emit multipleDatasetsTableRowClicked(column, spectrumid, peakid, datatypeview, peakshape, databasemodel->item(row, 0)->text().toStdString(), databasemodel->item(row, 1)->text().toStdString(), databasemodel->item(row, 3)->text().toStdString());
			}
			else {
				emit multipleDatasetsTableRowClicked(column, spectrumid, peakid, datatypeview, peakshape, databasemodel->item(row, 1)->text().toStdString(), databasemodel->item(row, 0)->text().toStdString(), databasemodel->item(row, 2)->text().toStdString());
			}
		}
	}
}


void cMultipleDatasetsTableWidget::searchPubChemNamesOnlineREST() {
	//resetFilter();

	int iontypecol;
	int formulacol;
	int theoreticalmzcol;

	if (parameters->mode == compoundsearch) {
		iontypecol = 0;
		formulacol = 1;
		theoreticalmzcol = 2;
	}
	else {
		iontypecol = 1;
		formulacol = 2;
		theoreticalmzcol = 3;
	}

	set<string> formulas;
	map<string, cRowItemInfo> formulasmap;
	multimap<double, string> invertedmultimap;
	//map<string, set<int> > scanids;
	set<string> errorset;
	//QStandardItem* itemid;
	QStandardItem* itemiontype;
	QStandardItem* itemtheoreticalmz;
	//QStandardItem* itemexperimentalint;
	QStandardItem* itemname;
	ostringstream outhtml;

	cRowItemInfo rowitem;
	string tmpstr;

	for (int i = 0; i < proxymodel->rowCount(); i++) {
		//itemid = databasemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, idcol)));
		itemiontype = databasemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, iontypecol)));
		itemtheoreticalmz = databasemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, theoreticalmzcol)));
		//itemexperimentalint = databasemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, experimentalintcol)));
		itemname = databasemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, formulacol)));

		if (/*itemid &&*/ itemiontype && itemtheoreticalmz && /*itemexperimentalint &&*/ itemname) {
			formulas.insert(itemname->text().toStdString());

			rowitem.id = 0; //itemid->text().toInt();
			rowitem.iontype = itemiontype->text().toStdString();
			rowitem.theoreticalmz = itemtheoreticalmz->text().toDouble();
			rowitem.experimentalint = 0; //itemexperimentalint->text().toDouble();

			tmpstr = itemname->text().toStdString() + ", " + rowitem.iontype;

			if (formulasmap.count(tmpstr) == 0) {
				formulasmap[tmpstr] = rowitem;
			}
			//else {
			//	if (formulasmap[tmpstr].id == rowitem.id) {
			//		if (rowitem.experimentalint > formulasmap[tmpstr].experimentalint) {
			//			formulasmap[tmpstr].experimentalint = rowitem.experimentalint;
			//			formulasmap[tmpstr].theoreticalmz = rowitem.theoreticalmz;
			//		}
			//	}
			//}

			//if (scanids.count(tmpstr) == 0) {
			//	set<int> tmpset;
			//	tmpset.insert(rowitem.id);
			//	scanids[tmpstr] = tmpset;
			//}
			//else {
			//	scanids[tmpstr].insert(rowitem.id);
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

	for (auto& it : formulasmap) {
		invertedmultimap.insert(make_pair(it.second.theoreticalmz, it.first));
	}

	parameters->pchemresults.clear();
	vector<string> cidsvector;

	//vector<string> allcids;

	bool allempty = true;

	bool writelog = false;
	ofstream pchemlog;

	if (writelog) {
		pchemlog.open("pubchem.log", ofstream::out);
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
				if (writelog) {
					pchemlog << firstfutureresult;
				}
				firstfutureresult.clear();
			}

			if (!firstfutureresult.empty()) {
				allempty = false;
			}

			count = pubchemformulareader.getNumberOfCIDs(firstfutureresult);
			if (count > 0) {
				parameters->pchemresults.insert(make_pair(vformulas[i], count));
				pubchemformulareader.getCommaSeparatedCIDs(firstfutureresult, cidsvector[i], false);
				//pubchemformulareader.attachVectorOfCIDs(firstfutureresult, allcids);
			}

			if (firstfutureresult.find("Status:") != string::npos) {
				if (firstfutureresult.find("Status: 404") == string::npos) {
					errorset.insert(vformulas[i]);
				}
			}

			if (writelog) {
				pchemlog << "Formula: \"" << vformulas[i] << "\"" << endl;
				pchemlog << "Result: \"" << firstfutureresult << "\"" << endl;
				pchemlog << "Reduced result: \"" << cidsvector[i] << "\"" << endl;
				pchemlog << "-----" << endl << endl;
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
					if (writelog) {
						pchemlog << secondfutureresult;
					}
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

				if (writelog) {
					pchemlog << "Formula: \"" << vformulas[i] << "\"" << endl;
					pchemlog << "Result: \"" << secondfutureresult << "\"" << endl;
					pchemlog << "Reduced result: " << endl;
					for (auto& it : reducednames) {
						pchemlog << it << endl;
					}
					pchemlog << "-----" << endl << endl;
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
				tmpstr = it.second.substr(0, it.second.find(","));

				if (namesmap[tmpstr].size() > 0) {
					link = "https://pubchem.ncbi.nlm.nih.gov/#query=" + tmpstr;

					outhtml << "<div>";
					outhtml << std::fixed << std::setprecision(6);
					outhtml << "m/z " << it.first << ", " << it.second << ", <a href=\"" << link << "\">" << link << "</a> (";
					outhtml << parameters->pchemresults[tmpstr];
					outhtml << " compound";
					if (parameters->pchemresults[tmpstr] > 1) {
						outhtml << "s found";
					}
					outhtml << ")<br/>";

					//vector<int> scanidsvector;
					//if (scanids.count(it.second) == 1) {
					//	scanidsvector.assign(scanids[it.second].begin(), scanids[it.second].end());
					//}

					//outhtml << "Scans: ";
					//int scanssize = (int)scanidsvector.size();
					//for (int i = 0; i < scanssize; i++) {
					//	if (i == 0) {
					//		outhtml << scanidsvector[i];
					//		continue;
					//	}
					//	if (i == scanssize - 1) {
					//		if (scanidsvector[i - 1] + 1 == scanidsvector[i]) {
					//			outhtml << "-";
					//		}
					//		else {
					//			outhtml << ", ";
					//		}
					//		outhtml << scanidsvector[i];
					//		break;
					//	}
					//	if (scanidsvector[i - 1] + 1 == scanidsvector[i]) {
					//		if (scanidsvector[i] + 1 != scanidsvector[i + 1]) {
					//			outhtml << "-" << scanidsvector[i];
					//		}
					//	}
					//	else {
					//		outhtml << ", " << scanidsvector[i];
					//	}
					//}
					//outhtml << "<br/>";

					//if ((rtimes.size() > 0) && (rtimes[rtimes.size() - 1] > 0)) {
					//	outhtml << "RT: ";
					//	outhtml << std::fixed << std::setprecision(3);
					//	for (int i = 0; i < scanssize; i++) {
					//		if (i == 0) {
					//			outhtml << rtimes[scanidsvector[i] - 1];
					//			continue;
					//		}
					//		if (i == scanssize - 1) {
					//			if (scanidsvector[i - 1] + 1 == scanidsvector[i]) {
					//				outhtml << "-";
					//			}
					//			else {
					//				outhtml << ", ";
					//			}
					//			outhtml << rtimes[scanidsvector[i] - 1];
					//			break;
					//		}
					//		if (scanidsvector[i - 1] + 1 == scanidsvector[i]) {
					//			if (scanidsvector[i] + 1 != scanidsvector[i + 1]) {
					//				outhtml << "-" << rtimes[scanidsvector[i] - 1];
					//			}
					//		}
					//		else {
					//			outhtml << ", " << rtimes[scanidsvector[i] - 1];
					//		}
					//	}
					//	outhtml << "<br/>";
					//}

					outhtml << "Names: " << "<br/>";
					for (auto& it2 : namesmap[tmpstr]) {
						outhtml << it2 << "<br/>";
					}
					outhtml << "</div>";
				}
			}

		}

	}

	//ofstream of("out.sh");
	//for (auto& it : allcids) {
	//	of << "wget https://pubchem.ncbi.nlm.nih.gov/rest/pug_view/data/compound/" << it << "/xml -O " << it << ".xml" << endl;
	//}

	QThreadPool::globalInstance()->setMaxThreadCount(maxthreadsbackup);

	if (writelog) {
		pchemlog.close();
	}

	//resetFilter();

	prepareToShow(parameters, listoftheoreticalspectra, activefileid);

	emit filterSummaryTable();

	pubchemsearchwidget->setHTML(outhtml.str());
}


void cMultipleDatasetsTableWidget::searchPubChemNamesOnline() {
	//resetFilter();

	int iontypecol;
	int formulacol;
	int theoreticalmzcol;

	if (parameters->mode == compoundsearch) {
		iontypecol = 0;
		formulacol = 1;
		theoreticalmzcol = 2;
	}
	else {
		iontypecol = 1;
		formulacol = 2;
		theoreticalmzcol = 3;
	}

	set<string> formulas;
	map<string, cRowItemInfo> formulasmap;
	multimap<double, string> invertedmultimap;
	//map<string, set<int> > scanids;
	//set<string> errorset;
	//QStandardItem* itemid;
	QStandardItem* itemiontype;
	QStandardItem* itemtheoreticalmz;
	//QStandardItem* itemexperimentalint;
	QStandardItem* itemname;
	ostringstream outhtml;
	bool errormsg = false;

	cRowItemInfo rowitem;
	string tmpstr;

	for (int i = 0; i < proxymodel->rowCount(); i++) {
		//itemid = databasemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, idcol)));
		itemiontype = databasemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, iontypecol)));
		itemtheoreticalmz = databasemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, theoreticalmzcol)));
		//itemexperimentalint = databasemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, experimentalintcol)));
		itemname = databasemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, formulacol)));

		if (/*itemid &&*/ itemiontype && itemtheoreticalmz && /*itemexperimentalint &&*/ itemname) {
			formulas.insert(itemname->text().toStdString());

			rowitem.id = 0; //itemid->text().toInt();
			rowitem.iontype = itemiontype->text().toStdString();
			rowitem.theoreticalmz = itemtheoreticalmz->text().toDouble();
			rowitem.experimentalint = 0; //itemexperimentalint->text().toDouble();

			tmpstr = itemname->text().toStdString() + ", " + rowitem.iontype;

			if (formulasmap.count(tmpstr) == 0) {
				formulasmap[tmpstr] = rowitem;
			}
			//else {
			//	if (formulasmap[tmpstr].id == rowitem.id) {
			//		if (rowitem.experimentalint > formulasmap[tmpstr].experimentalint) {
			//			formulasmap[tmpstr].experimentalint = rowitem.experimentalint;
			//			formulasmap[tmpstr].theoreticalmz = rowitem.theoreticalmz;
			//		}
			//	}
			//}

			//if (scanids.count(tmpstr) == 0) {
			//	set<int> tmpset;
			//	tmpset.insert(rowitem.id);
			//	scanids[tmpstr] = tmpset;
			//}
			//else {
			//	scanids[tmpstr].insert(rowitem.id);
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

	for (auto& it : formulasmap) {
		invertedmultimap.insert(make_pair(it.second.theoreticalmz, it.first));
	}

	parameters->pchemresults.clear();

	multimap<string, string> formulatocid;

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
					if (parameters->mode == compoundsearch) {
						formulatocid.insert(make_pair(addOnesToFormula(it.first), tmpformulacid));
					}
					else {
						formulatocid.insert(make_pair(it.first, tmpformulacid));
					}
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
							//cout << it.first << " " << it2.first << " " << it2.second << endl;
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
				parameters->pchemresults[it.first] = (int)it.second.size();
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

					if (parameters->pchemresults[tmpstr] == 1) {
						outhtml << parameters->pchemresults[tmpstr] << " name found:";
					}
					else {
						outhtml << parameters->pchemresults[tmpstr] << " names found:";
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

	//resetFilter();

	prepareToShow(parameters, listoftheoreticalspectra, activefileid);

	emit filterSummaryTable();

	pubchemsearchwidget->setHTML(outhtml.str());
}


void cMultipleDatasetsTableWidget::searchPubChemNamesOffline() {
	//resetFilter();

	int iontypecol;
	int formulacol;
	int theoreticalmzcol;

	if (parameters->mode == compoundsearch) {
		iontypecol = 0;
		formulacol = 1;
		theoreticalmzcol = 2;
	}
	else {
		iontypecol = 1;
		formulacol = 2;
		theoreticalmzcol = 3;
	}

	set<string> formulas;
	map<string, cRowItemInfo> formulasmap;
	multimap<double, string> invertedmultimap;
	//map<string, set<int> > scanids;
	//set<string> errorset;
	//QStandardItem* itemid;
	QStandardItem* itemiontype;
	QStandardItem* itemtheoreticalmz;
	//QStandardItem* itemexperimentalint;
	QStandardItem* itemname;
	ostringstream outhtml;
	bool errormsg = false;

	cRowItemInfo rowitem;
	string tmpstr;

	for (int i = 0; i < proxymodel->rowCount(); i++) {
		//itemid = databasemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, idcol)));
		itemiontype = databasemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, iontypecol)));
		itemtheoreticalmz = databasemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, theoreticalmzcol)));
		//itemexperimentalint = databasemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, experimentalintcol)));
		itemname = databasemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, formulacol)));

		if (/*itemid &&*/ itemiontype && itemtheoreticalmz && /*itemexperimentalint &&*/ itemname) {
			formulas.insert(itemname->text().toStdString());

			rowitem.id = 0; //itemid->text().toInt();
			rowitem.iontype = itemiontype->text().toStdString();
			rowitem.theoreticalmz = itemtheoreticalmz->text().toDouble();
			rowitem.experimentalint = 0; //itemexperimentalint->text().toDouble();

			tmpstr = itemname->text().toStdString() + ", " + rowitem.iontype;

			if (formulasmap.count(tmpstr) == 0) {
				formulasmap[tmpstr] = rowitem;
			}
			//else {
			//	if (formulasmap[tmpstr].id == rowitem.id) {
			//		if (rowitem.experimentalint > formulasmap[tmpstr].experimentalint) {
			//			formulasmap[tmpstr].experimentalint = rowitem.experimentalint;
			//			formulasmap[tmpstr].theoreticalmz = rowitem.theoreticalmz;
			//		}
			//	}
			//}

			//if (scanids.count(tmpstr) == 0) {
			//	set<int> tmpset;
			//	tmpset.insert(rowitem.id);
			//	scanids[tmpstr] = tmpset;
			//}
			//else {
			//	scanids[tmpstr].insert(rowitem.id);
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

	for (auto& it : formulasmap) {
		invertedmultimap.insert(make_pair(it.second.theoreticalmz, it.first));
	}

	vector<string> xformulas;
	for (auto& it : formulas) {
		xformulas.push_back(it);
	}

	parameters->pchemresults.clear();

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
		prepareToShow(parameters, listoftheoreticalspectra, activefileid);
		emit filterSummaryTable();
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
		prepareToShow(parameters, listoftheoreticalspectra, activefileid);
		emit filterSummaryTable();
		pubchemsearchwidget->setHTML("");

		delete progress;

		return;
	}

	if (parameters->mode == compoundsearch) {
		for (size_t i = 0; i < wformula.size(); i++) {
			wformula[i] = addOnesToFormula(wformula[i]);
		}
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
		parameters->pchemresults[it.first] = it.second;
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

			if (parameters->pchemresults[tmpstr] == 1) {
				outhtml << parameters->pchemresults[tmpstr] << " name found:";
			}
			else {
				outhtml << parameters->pchemresults[tmpstr] << " names found:";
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

	prepareToShow(parameters, listoftheoreticalspectra, activefileid);

	emit filterSummaryTable();

	pubchemsearchwidget->setHTML(outhtml.str());

	delete progress;
}


void cMultipleDatasetsTableWidget::searchPubChemTaxonsOnline() {
	//resetFilter();

	int iontypecol;
	int formulacol;
	int theoreticalmzcol;

	if (parameters->mode == compoundsearch) {
		iontypecol = 0;
		formulacol = 1;
		theoreticalmzcol = 2;
	}
	else {
		iontypecol = 1;
		formulacol = 2;
		theoreticalmzcol = 3;
	}

	set<string> formulas;
	map<string, cRowItemInfo> formulasmap;
	multimap<double, string> invertedmultimap;
	//map<string, set<int> > scanids;
	//set<string> errorset;
	//QStandardItem* itemid;
	QStandardItem* itemiontype;
	QStandardItem* itemtheoreticalmz;
	//QStandardItem* itemexperimentalint;
	QStandardItem* itemname;
	ostringstream outhtml;
	bool errormsg = false;

	cRowItemInfo rowitem;
	string tmpstr;

	for (int i = 0; i < proxymodel->rowCount(); i++) {
		//itemid = databasemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, idcol)));
		itemiontype = databasemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, iontypecol)));
		itemtheoreticalmz = databasemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, theoreticalmzcol)));
		//itemexperimentalint = databasemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, experimentalintcol)));
		itemname = databasemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, formulacol)));

		if (/*itemid &&*/ itemiontype && itemtheoreticalmz && /*itemexperimentalint &&*/ itemname) {
			formulas.insert(itemname->text().toStdString());

			rowitem.id = 0; //itemid->text().toInt();
			rowitem.iontype = itemiontype->text().toStdString();
			rowitem.theoreticalmz = itemtheoreticalmz->text().toDouble();
			rowitem.experimentalint = 0; //itemexperimentalint->text().toDouble();

			tmpstr = itemname->text().toStdString() + ", " + rowitem.iontype;

			if (formulasmap.count(tmpstr) == 0) {
				formulasmap[tmpstr] = rowitem;
			}
			//else {
			//	if (formulasmap[tmpstr].id == rowitem.id) {
			//		if (rowitem.experimentalint > formulasmap[tmpstr].experimentalint) {
			//			formulasmap[tmpstr].experimentalint = rowitem.experimentalint;
			//			formulasmap[tmpstr].theoreticalmz = rowitem.theoreticalmz;
			//		}
			//	}
			//}

			//if (scanids.count(tmpstr) == 0) {
			//	set<int> tmpset;
			//	tmpset.insert(rowitem.id);
			//	scanids[tmpstr] = tmpset;
			//}
			//else {
			//	scanids[tmpstr].insert(rowitem.id);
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

	for (auto& it : formulasmap) {
		invertedmultimap.insert(make_pair(it.second.theoreticalmz, it.first));
	}

	parameters->pchemresults.clear();

	multimap<string, string> formulatocid;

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
				//cout << it->first << " " << it->second << endl;

				tmpformulapos = it.second.rfind('/');
				if (tmpformulapos != string::npos) {
					tmpformulacid = it.second.substr(tmpformulapos + 1);
					if (parameters->mode == compoundsearch) {
						formulatocid.insert(make_pair(addOnesToFormula(it.first), tmpformulacid));
					}
					else {
						formulatocid.insert(make_pair(it.first, tmpformulacid));
					}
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
						parameters->pchemresults[it.first] = (int)it.second.size();
					}

					for (auto& it : formulatocid) {
						if (parameters->pchemresults.count(it.first) == 0) {
							parameters->pchemresults[it.first] = 0;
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

	//resetFilter();

	prepareToShow(parameters, listoftheoreticalspectra, activefileid);

	emit filterSummaryTable();

	pubchemsearchwidget->setHTML(outhtml.str());
}


void cMultipleDatasetsTableWidget::searchPubChemTaxonsOffline() {
	//resetFilter();

	int iontypecol;
	int formulacol;
	int theoreticalmzcol;

	if (parameters->mode == compoundsearch) {
		iontypecol = 0;
		formulacol = 1;
		theoreticalmzcol = 2;
	}
	else {
		iontypecol = 1;
		formulacol = 2;
		theoreticalmzcol = 3;
	}

	set<string> formulas;
	map<string, cRowItemInfo> formulasmap;
	multimap<double, string> invertedmultimap;
	//map<string, set<int> > scanids;
	//set<string> errorset;
	//QStandardItem* itemid;
	QStandardItem* itemiontype;
	QStandardItem* itemtheoreticalmz;
	//QStandardItem* itemexperimentalint;
	QStandardItem* itemname;
	ostringstream outhtml;
	bool errormsg = false;

	cRowItemInfo rowitem;
	string tmpstr;

	for (int i = 0; i < proxymodel->rowCount(); i++) {
		//itemid = databasemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, idcol)));
		itemiontype = databasemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, iontypecol)));
		itemtheoreticalmz = databasemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, theoreticalmzcol)));
		//itemexperimentalint = databasemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, experimentalintcol)));
		itemname = databasemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, formulacol)));

		if (/*itemid &&*/ itemiontype && itemtheoreticalmz && /*itemexperimentalint &&*/ itemname) {
			formulas.insert(itemname->text().toStdString());

			rowitem.id = 0; //itemid->text().toInt();
			rowitem.iontype = itemiontype->text().toStdString();
			rowitem.theoreticalmz = itemtheoreticalmz->text().toDouble();
			rowitem.experimentalint = 0; //itemexperimentalint->text().toDouble();

			tmpstr = itemname->text().toStdString() + ", " + rowitem.iontype;

			if (formulasmap.count(tmpstr) == 0) {
				formulasmap[tmpstr] = rowitem;
			}
			//else {
			//	if (formulasmap[tmpstr].id == rowitem.id) {
			//		if (rowitem.experimentalint > formulasmap[tmpstr].experimentalint) {
			//			formulasmap[tmpstr].experimentalint = rowitem.experimentalint;
			//			formulasmap[tmpstr].theoreticalmz = rowitem.theoreticalmz;
			//		}
			//	}
			//}

			//if (scanids.count(tmpstr) == 0) {
			//	set<int> tmpset;
			//	tmpset.insert(rowitem.id);
			//	scanids[tmpstr] = tmpset;
			//}
			//else {
			//	scanids[tmpstr].insert(rowitem.id);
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

	for (auto& it : formulasmap) {
		invertedmultimap.insert(make_pair(it.second.theoreticalmz, it.first));
	}

	vector<string> xformulas;
	for (auto& it : formulas) {
		xformulas.push_back(it);
	}

	parameters->pchemresults.clear();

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
		prepareToShow(parameters, listoftheoreticalspectra, activefileid);
		emit filterSummaryTable();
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
		prepareToShow(parameters, listoftheoreticalspectra, activefileid);
		emit filterSummaryTable();
		pubchemsearchwidget->setHTML("");

		delete progress;

		return;
	}

	if (parameters->mode == compoundsearch) {
		for (size_t i = 0; i < wformula.size(); i++) {
			wformula[i] = addOnesToFormula(wformula[i]);
		}
	}

	map<string, set<string> > reducedwformulamap;

	for (size_t i = 0; i < wformula.size(); i++) {
		if (!wtaxon[i].empty()) {
			reducedwformulamap[wformula[i]].insert(wtaxon[i]);
		}
		else {
			parameters->pchemresults[wformula[i]] = 0;
		}
	}

	for (auto& it : reducedwformulamap) {
		parameters->pchemresults[it.first] = (int)it.second.size();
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

	prepareToShow(parameters, listoftheoreticalspectra, activefileid);

	emit filterSummaryTable();

	pubchemsearchwidget->setHTML(outhtml.str());

	delete progress;
}


void cMultipleDatasetsTableWidget::searchPubChemReferencesOnline(bool searchkeywords) {
	//resetFilter();

	int iontypecol;
	int formulacol;
	int theoreticalmzcol;

	if (parameters->mode == compoundsearch) {
		iontypecol = 0;
		formulacol = 1;
		theoreticalmzcol = 2;
	}
	else {
		iontypecol = 1;
		formulacol = 2;
		theoreticalmzcol = 3;
	}

	set<string> formulas;
	map<string, cRowItemInfo> formulasmap;
	multimap<double, string> invertedmultimap;
	//map<string, set<int> > scanids;
	//set<string> errorset;
	//QStandardItem* itemid;
	QStandardItem* itemiontype;
	QStandardItem* itemtheoreticalmz;
	//QStandardItem* itemexperimentalint;
	QStandardItem* itemname;
	ostringstream outhtml;
	bool errormsg = false;

	cRowItemInfo rowitem;
	string tmpstr;

	for (int i = 0; i < proxymodel->rowCount(); i++) {
		//itemid = databasemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, idcol)));
		itemiontype = databasemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, iontypecol)));
		itemtheoreticalmz = databasemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, theoreticalmzcol)));
		//itemexperimentalint = databasemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, experimentalintcol)));
		itemname = databasemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, formulacol)));

		if (/*itemid &&*/ itemiontype && itemtheoreticalmz && /*itemexperimentalint &&*/ itemname) {
			formulas.insert(itemname->text().toStdString());

			rowitem.id = 0; //itemid->text().toInt();
			rowitem.iontype = itemiontype->text().toStdString();
			rowitem.theoreticalmz = itemtheoreticalmz->text().toDouble();
			rowitem.experimentalint = 0; //itemexperimentalint->text().toDouble();

			tmpstr = itemname->text().toStdString() + ", " + rowitem.iontype;

			if (formulasmap.count(tmpstr) == 0) {
				formulasmap[tmpstr] = rowitem;
			}
			//else {
			//	if (formulasmap[tmpstr].id == rowitem.id) {
			//		if (rowitem.experimentalint > formulasmap[tmpstr].experimentalint) {
			//			formulasmap[tmpstr].experimentalint = rowitem.experimentalint;
			//			formulasmap[tmpstr].theoreticalmz = rowitem.theoreticalmz;
			//		}
			//	}
			//}

			//if (scanids.count(tmpstr) == 0) {
			//	set<int> tmpset;
			//	tmpset.insert(rowitem.id);
			//	scanids[tmpstr] = tmpset;
			//}
			//else {
			//	scanids[tmpstr].insert(rowitem.id);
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

	for (auto& it : formulasmap) {
		invertedmultimap.insert(make_pair(it.second.theoreticalmz, it.first));
	}

	parameters->pchemresults.clear();

	multimap<string, string> formulatocid;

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
					if (parameters->mode == compoundsearch) {
						formulatocid.insert(make_pair(addOnesToFormula(it.first), tmpformulacid));
					}
					else {
						formulatocid.insert(make_pair(it.first, tmpformulacid));
					}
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
							if (parameters->pchemresults.count(reducedwformula[i]) == 1) {
								if (numofkeywords > parameters->pchemresults[reducedwformula[i]]) {
									parameters->pchemresults[reducedwformula[i]] = numofkeywords;
								}
							}
							else {
								//if (numofkeywords > 0) {
									parameters->pchemresults.insert(make_pair(reducedwformula[i], numofkeywords));
								//}
							}

							for (auto& it : formulatocid) {
								if (parameters->pchemresults.count(it.first) == 0) {
									parameters->pchemresults[it.first] = 0;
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
							parameters->pchemresults[it.first] = (int)it.second.size();
						}

						for (auto& it : formulatocid) {
							if (parameters->pchemresults.count(it.first) == 0) {
								parameters->pchemresults[it.first] = 0;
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

	//resetFilter();

	prepareToShow(parameters, listoftheoreticalspectra, activefileid);

	emit filterSummaryTable();

	pubchemsearchwidget->setHTML(outhtml.str());
}


void cMultipleDatasetsTableWidget::searchPubChemReferencesOffline(bool searchkeywords) {
	//resetFilter();

	int iontypecol;
	int formulacol;
	int theoreticalmzcol;

	if (parameters->mode == compoundsearch) {
		iontypecol = 0;
		formulacol = 1;
		theoreticalmzcol = 2;
	}
	else {
		iontypecol = 1;
		formulacol = 2;
		theoreticalmzcol = 3;
	}

	set<string> formulas;
	map<string, cRowItemInfo> formulasmap;
	multimap<double, string> invertedmultimap;
	//map<string, set<int> > scanids;
	set<string> errorset;
	//QStandardItem* itemid;
	QStandardItem* itemiontype;
	QStandardItem* itemtheoreticalmz;
	//QStandardItem* itemexperimentalint;
	QStandardItem* itemname;
	ostringstream outhtml;
	bool errormsg = false;

	cRowItemInfo rowitem;
	string tmpstr;

	for (int i = 0; i < proxymodel->rowCount(); i++) {
		//itemid = databasemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, idcol)));
		itemiontype = databasemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, iontypecol)));
		itemtheoreticalmz = databasemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, theoreticalmzcol)));
		//itemexperimentalint = databasemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, experimentalintcol)));
		itemname = databasemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, formulacol)));

		if (/*itemid &&*/ itemiontype && itemtheoreticalmz && /*itemexperimentalint &&*/ itemname) {
			formulas.insert(itemname->text().toStdString());

			rowitem.id = 0; //itemid->text().toInt();
			rowitem.iontype = itemiontype->text().toStdString();
			rowitem.theoreticalmz = itemtheoreticalmz->text().toDouble();
			rowitem.experimentalint = 0; //itemexperimentalint->text().toDouble();

			tmpstr = itemname->text().toStdString() + ", " + rowitem.iontype;

			if (formulasmap.count(tmpstr) == 0) {
				formulasmap[tmpstr] = rowitem;
			}
			//else {
			//	if (formulasmap[tmpstr].id == rowitem.id) {
			//		if (rowitem.experimentalint > formulasmap[tmpstr].experimentalint) {
			//			formulasmap[tmpstr].experimentalint = rowitem.experimentalint;
			//			formulasmap[tmpstr].theoreticalmz = rowitem.theoreticalmz;
			//		}
			//	}
			//}

			//if (scanids.count(tmpstr) == 0) {
			//	set<int> tmpset;
			//	tmpset.insert(rowitem.id);
			//	scanids[tmpstr] = tmpset;
			//}
			//else {
			//	scanids[tmpstr].insert(rowitem.id);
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

	for (auto& it : formulasmap) {
		invertedmultimap.insert(make_pair(it.second.theoreticalmz, it.first));
	}

	vector<string> xformulas;
	for (auto& it : formulas) {
		xformulas.push_back(it);
	}

	parameters->pchemresults.clear();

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
		prepareToShow(parameters, listoftheoreticalspectra, activefileid);
		emit filterSummaryTable();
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
		prepareToShow(parameters, listoftheoreticalspectra, activefileid);
		emit filterSummaryTable();
		pubchemsearchwidget->setHTML("");

		delete progress;

		return;
	}

	if (parameters->mode == compoundsearch) {
		for (size_t i = 0; i < wformula.size(); i++) {
			wformula[i] = addOnesToFormula(wformula[i]);
		}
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

				parameters->pchemresults[wformula[i]] = 0;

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
			if (parameters->pchemresults.count(reducedwformula[i]) == 1) {
				if (numofkeywords > parameters->pchemresults[reducedwformula[i]]) {
					parameters->pchemresults[reducedwformula[i]] = numofkeywords;
				}
			}
			else {
				//if (numofkeywords > 0) {
					parameters->pchemresults.insert(make_pair(reducedwformula[i], numofkeywords));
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
				parameters->pchemresults[wformula[i]] = 0;
			}
		}

		for (auto& it : reducedwformulamap) {
			parameters->pchemresults[it.first] = (int)it.second.size();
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

	prepareToShow(parameters, listoftheoreticalspectra, activefileid);

	emit filterSummaryTable();

	pubchemsearchwidget->setHTML(outhtml.str());

	delete progress;

}


void cMultipleDatasetsTableWidget::searchPubChem() {
	if (!parameters) {
		return;
	}

	if ((parameters->mode != dereplication) && (parameters->mode != compoundsearch)) {
		QMessageBox msgBox;
		QString msg = "This feature is available only in 'Compare Peaklist(s) with Database - MS, LC-MS, MSI' and 'Compound Search - MS, LC-MS, MSI' modes !";
		msgBox.setText(msg);
		msgBox.exec();
		return;
	}

	bool repeatsearch = false;
	if (!pubchemsearchwidget->getHTML().empty()) {
		QMessageBox::StandardButton reply;
		reply = QMessageBox::question(this, "Search PubChem...", "Search again ?", QMessageBox::Yes | QMessageBox::No);

		if (reply == QMessageBox::Yes) {
			repeatsearch = true;
		}
	}

	if (repeatsearch || pubchemsearchwidget->getHTML().empty()) {

		const QStringList items { 
			tr("Names (online)"),
			tr("Names (online, old version)"),
			tr("Taxa (online)"),
			tr("References (online)"),
			tr("Keywords in Reference Titles (online)"),
			tr("Names (custom SPARQL endpoint)"),
			tr("Taxa (custom SPARQL endpoint)"), 
			tr("References (custom SPARQL endpoint)"), 
			tr("Keywords in Reference Titles (custom SPARQL endpoint)") };

		bool ok;
		QString item = QInputDialog::getItem(this, tr("Search PubChem..."), tr("Search for:"), items, lastpubchemoption, false, &ok);
		if (ok && !item.isEmpty()) {

			if (item.toStdString().compare(items[0].toStdString()) == 0) {
				lastpubchemoption = 0;
				searchPubChemNamesOnline();
			}

			if (item.toStdString().compare(items[1].toStdString()) == 0) {
				lastpubchemoption = 1;
				searchPubChemNamesOnlineREST();
			}

			if (item.toStdString().compare(items[2].toStdString()) == 0) {
				lastpubchemoption = 2;
				searchPubChemTaxonsOnline();
			}

			if (item.toStdString().compare(items[3].toStdString()) == 0) {
				lastpubchemoption = 3;
				searchPubChemReferencesOnline(false);
			}

			if (item.toStdString().compare(items[4].toStdString()) == 0) {
				lastpubchemoption = 4;
				searchPubChemReferencesOnline(true);
			}

			if (item.toStdString().compare(items[5].toStdString()) == 0) {
				lastpubchemoption = 5;
				searchPubChemNamesOffline();
			}

			if (item.toStdString().compare(items[6].toStdString()) == 0) {
				lastpubchemoption = 6;
				searchPubChemTaxonsOffline();
			}

			if (item.toStdString().compare(items[7].toStdString()) == 0) {
				lastpubchemoption = 7;
				searchPubChemReferencesOffline(false);
			}

			if (item.toStdString().compare(items[8].toStdString()) == 0) {
				lastpubchemoption = 8;
				searchPubChemReferencesOffline(true);
			}

		}

	}

	pubchemsearchwidget->show();
	pubchemsearchwidget->activateWindow();
	if (pubchemsearchwidget->isMinimized()) {
		pubchemsearchwidget->showNormal();
	}
}


void cMultipleDatasetsTableWidget::searchWikidataKeywords() {
	//resetFilter();

	int iontypecol;
	int formulacol;
	int theoreticalmzcol;

	if (parameters->mode == compoundsearch) {
		iontypecol = 0;
		formulacol = 1;
		theoreticalmzcol = 2;
	}
	else {
		iontypecol = 1;
		formulacol = 2;
		theoreticalmzcol = 3;
	}

	set<string> formulas;
	map<string, cRowItemInfo> formulasmap;
	//multimap<double, string> invertedmultimap;
	//map<string, set<int> > scanids;
	set<string> errorset;
	//QStandardItem* itemid;
	QStandardItem* itemiontype;
	QStandardItem* itemtheoreticalmz;
	//QStandardItem* itemexperimentalint;
	QStandardItem* itemname;
	ostringstream outhtml;

	cRowItemInfo rowitem;
	string tmpstr;

	for (int i = 0; i < proxymodel->rowCount(); i++) {
		//itemid = databasemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, idcol)));
		itemiontype = databasemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, iontypecol)));
		itemtheoreticalmz = databasemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, theoreticalmzcol)));
		//itemexperimentalint = databasemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, experimentalintcol)));
		itemname = databasemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, formulacol)));

		if (/*itemid &&*/ itemiontype && itemtheoreticalmz && /*itemexperimentalint &&*/ itemname) {
			formulas.insert(itemname->text().toStdString());

			rowitem.id = 0; //itemid->text().toInt();
			rowitem.iontype = itemiontype->text().toStdString();
			rowitem.theoreticalmz = itemtheoreticalmz->text().toDouble();
			rowitem.experimentalint = 0; //itemexperimentalint->text().toDouble();

			tmpstr = itemname->text().toStdString() + ", " + rowitem.iontype;

			if (formulasmap.count(tmpstr) == 0) {
				formulasmap[tmpstr] = rowitem;
			}
			//else {
			//	if (formulasmap[tmpstr].id == rowitem.id) {
			//		if (rowitem.experimentalint > formulasmap[tmpstr].experimentalint) {
			//			formulasmap[tmpstr].experimentalint = rowitem.experimentalint;
			//			formulasmap[tmpstr].theoreticalmz = rowitem.theoreticalmz;
			//		}
			//	}
			//}

			//if (scanids.count(tmpstr) == 0) {
			//	set<int> tmpset;
			//	tmpset.insert(rowitem.id);
			//	scanids[tmpstr] = tmpset;
			//}
			//else {
			//	scanids[tmpstr].insert(rowitem.id);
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

		parameters->wikidataresults.clear();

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
				QString body = queries[i].substr(queries[i].find('?')+1).c_str();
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

		if (parameters->mode == compoundsearch) {
			for (size_t i = 0; i < wformula.size(); i++) {
				wformula[i] = addOnesToFormula(wformula[i]);
			}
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
					if (parameters->wikidataresults.count(wformula[i]) == 1) {
						if (numofkeywords > parameters->wikidataresults[wformula[i]]) {
							parameters->wikidataresults[wformula[i]] = numofkeywords;
						}
					}
					else {
						if (numofkeywords > 0) {
							parameters->wikidataresults.insert(make_pair(wformula[i], numofkeywords));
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

			prepareToShow(parameters, listoftheoreticalspectra, activefileid);

			emit filterSummaryTable();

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
				if (parameters->wikidataresults.count(reducedwformula[i]) == 1) {
					if (numofkeywords > parameters->wikidataresults[reducedwformula[i]]) {
						parameters->wikidataresults[reducedwformula[i]] = numofkeywords;
					}
				}
				else {
					//if (numofkeywords > 0) {
						parameters->wikidataresults.insert(make_pair(reducedwformula[i], numofkeywords));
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

			prepareToShow(parameters, listoftheoreticalspectra, activefileid);

			emit filterSummaryTable();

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


void cMultipleDatasetsTableWidget::searchWikidataNames() {
	//resetFilter();

	int iontypecol;
	int formulacol;
	int theoreticalmzcol;

	if (parameters->mode == compoundsearch) {
		iontypecol = 0;
		formulacol = 1;
		theoreticalmzcol = 2;
	}
	else {
		iontypecol = 1;
		formulacol = 2;
		theoreticalmzcol = 3;
	}

	set<string> formulas;
	map<string, cRowItemInfo> formulasmap;
	//multimap<double, string> invertedmultimap;
	//map<string, set<int> > scanids;
	set<string> errorset;
	//QStandardItem* itemid;
	QStandardItem* itemiontype;
	QStandardItem* itemtheoreticalmz;
	//QStandardItem* itemexperimentalint;
	QStandardItem* itemname;
	ostringstream outhtml;

	cRowItemInfo rowitem;
	string tmpstr;

	for (int i = 0; i < proxymodel->rowCount(); i++) {
		//itemid = databasemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, idcol)));
		itemiontype = databasemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, iontypecol)));
		itemtheoreticalmz = databasemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, theoreticalmzcol)));
		//itemexperimentalint = databasemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, experimentalintcol)));
		itemname = databasemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, formulacol)));

		if (/*itemid &&*/ itemiontype && itemtheoreticalmz && /*itemexperimentalint &&*/ itemname) {
			formulas.insert(itemname->text().toStdString());

			rowitem.id = 0; //itemid->text().toInt();
			rowitem.iontype = itemiontype->text().toStdString();
			rowitem.theoreticalmz = itemtheoreticalmz->text().toDouble();
			rowitem.experimentalint = 0; //itemexperimentalint->text().toDouble();

			tmpstr = itemname->text().toStdString() + ", " + rowitem.iontype;

			if (formulasmap.count(tmpstr) == 0) {
				formulasmap[tmpstr] = rowitem;
			}
			//else {
			//	if (formulasmap[tmpstr].id == rowitem.id) {
			//		if (rowitem.experimentalint > formulasmap[tmpstr].experimentalint) {
			//			formulasmap[tmpstr].experimentalint = rowitem.experimentalint;
			//			formulasmap[tmpstr].theoreticalmz = rowitem.theoreticalmz;
			//		}
			//	}
			//}

			//if (scanids.count(tmpstr) == 0) {
			//	set<int> tmpset;
			//	tmpset.insert(rowitem.id);
			//	scanids[tmpstr] = tmpset;
			//}
			//else {
			//	scanids[tmpstr].insert(rowitem.id);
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

	parameters->wikidataresults.clear();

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

	if (parameters->mode == compoundsearch) {
		for (size_t i = 0; i < wformula.size(); i++) {
			wformula[i] = addOnesToFormula(wformula[i]);
		}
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
		parameters->wikidataresults[it.first] = it.second;
	}

	for (size_t i = 0; i < wformula.size(); i++) {
		if ((i == 0) || (wformula[i].compare(wformula[i - 1]) != 0)) {
			outhtml << "<br/>" << wformula[i] << ", ";
			if (parameters->wikidataresults[wformula[i]] == 1) {
				outhtml << parameters->wikidataresults[wformula[i]] << " item was found:";
			}
			else {
				outhtml << parameters->wikidataresults[wformula[i]] << " items were found:";
			}
			outhtml << "<br/>";
		}

		outhtml << "<a href=\"https://www.wikidata.org/wiki/" << witem[i] << "\">" << witem[i] << "</a>, " << witemlabel[i];
		outhtml << "<br/>";
	}

	prepareToShow(parameters, listoftheoreticalspectra, activefileid);

	emit filterSummaryTable();

	wikidatasearchwidget->setHTML(outhtml.str());

	delete progress;

}


void cMultipleDatasetsTableWidget::searchWikidataTaxons() {
	//resetFilter();

	int iontypecol;
	int formulacol;
	int theoreticalmzcol;

	if (parameters->mode == compoundsearch) {
		iontypecol = 0;
		formulacol = 1;
		theoreticalmzcol = 2;
	}
	else {
		iontypecol = 1;
		formulacol = 2;
		theoreticalmzcol = 3;
	}

	set<string> formulas;
	map<string, cRowItemInfo> formulasmap;
	//multimap<double, string> invertedmultimap;
	//map<string, set<int> > scanids;
	set<string> errorset;
	//QStandardItem* itemid;
	QStandardItem* itemiontype;
	QStandardItem* itemtheoreticalmz;
	//QStandardItem* itemexperimentalint;
	QStandardItem* itemname;
	ostringstream outhtml;

	cRowItemInfo rowitem;
	string tmpstr;

	for (int i = 0; i < proxymodel->rowCount(); i++) {
		//itemid = databasemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, idcol)));
		itemiontype = databasemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, iontypecol)));
		itemtheoreticalmz = databasemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, theoreticalmzcol)));
		//itemexperimentalint = databasemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, experimentalintcol)));
		itemname = databasemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, formulacol)));

		if (/*itemid &&*/ itemiontype && itemtheoreticalmz && /*itemexperimentalint &&*/ itemname) {
			formulas.insert(itemname->text().toStdString());

			rowitem.id = 0; //itemid->text().toInt();
			rowitem.iontype = itemiontype->text().toStdString();
			rowitem.theoreticalmz = itemtheoreticalmz->text().toDouble();
			rowitem.experimentalint = 0; //itemexperimentalint->text().toDouble();

			tmpstr = itemname->text().toStdString() + ", " + rowitem.iontype;

			if (formulasmap.count(tmpstr) == 0) {
				formulasmap[tmpstr] = rowitem;
			}
			//else {
			//	if (formulasmap[tmpstr].id == rowitem.id) {
			//		if (rowitem.experimentalint > formulasmap[tmpstr].experimentalint) {
			//			formulasmap[tmpstr].experimentalint = rowitem.experimentalint;
			//			formulasmap[tmpstr].theoreticalmz = rowitem.theoreticalmz;
			//		}
			//	}
			//}

			//if (scanids.count(tmpstr) == 0) {
			//	set<int> tmpset;
			//	tmpset.insert(rowitem.id);
			//	scanids[tmpstr] = tmpset;
			//}
			//else {
			//	scanids[tmpstr].insert(rowitem.id);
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

	parameters->wikidataresults.clear();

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

	if (parameters->mode == compoundsearch) {
		for (size_t i = 0; i < wformula.size(); i++) {
			wformula[i] = addOnesToFormula(wformula[i]);
		}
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

			parameters->wikidataresults[wformula[i]] = 0;

		}

	}

	for (auto& it : formulataxon) {
		parameters->wikidataresults[it.first] = (int)it.second.size();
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

	prepareToShow(parameters, listoftheoreticalspectra, activefileid);

	emit filterSummaryTable();

	wikidatasearchwidget->setHTML(outhtml.str());

	delete progress;

}


void cMultipleDatasetsTableWidget::searchWikidataUseRole() {
	//resetFilter();

	int iontypecol;
	int formulacol;
	int theoreticalmzcol;

	if (parameters->mode == compoundsearch) {
		iontypecol = 0;
		formulacol = 1;
		theoreticalmzcol = 2;
	}
	else {
		iontypecol = 1;
		formulacol = 2;
		theoreticalmzcol = 3;
	}

	set<string> formulas;
	map<string, cRowItemInfo> formulasmap;
	//multimap<double, string> invertedmultimap;
	//map<string, set<int> > scanids;
	set<string> errorset;
	//QStandardItem* itemid;
	QStandardItem* itemiontype;
	QStandardItem* itemtheoreticalmz;
	//QStandardItem* itemexperimentalint;
	QStandardItem* itemname;
	ostringstream outhtml;

	cRowItemInfo rowitem;
	string tmpstr;

	for (int i = 0; i < proxymodel->rowCount(); i++) {
		//itemid = databasemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, idcol)));
		itemiontype = databasemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, iontypecol)));
		itemtheoreticalmz = databasemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, theoreticalmzcol)));
		//itemexperimentalint = databasemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, experimentalintcol)));
		itemname = databasemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, formulacol)));

		if (/*itemid &&*/ itemiontype && itemtheoreticalmz && /*itemexperimentalint &&*/ itemname) {
			formulas.insert(itemname->text().toStdString());

			rowitem.id = 0; //itemid->text().toInt();
			rowitem.iontype = itemiontype->text().toStdString();
			rowitem.theoreticalmz = itemtheoreticalmz->text().toDouble();
			rowitem.experimentalint = 0; //itemexperimentalint->text().toDouble();

			tmpstr = itemname->text().toStdString() + ", " + rowitem.iontype;

			if (formulasmap.count(tmpstr) == 0) {
				formulasmap[tmpstr] = rowitem;
			}
			//else {
			//	if (formulasmap[tmpstr].id == rowitem.id) {
			//		if (rowitem.experimentalint > formulasmap[tmpstr].experimentalint) {
			//			formulasmap[tmpstr].experimentalint = rowitem.experimentalint;
			//			formulasmap[tmpstr].theoreticalmz = rowitem.theoreticalmz;
			//		}
			//	}
			//}

			//if (scanids.count(tmpstr) == 0) {
			//	set<int> tmpset;
			//	tmpset.insert(rowitem.id);
			//	scanids[tmpstr] = tmpset;
			//}
			//else {
			//	scanids[tmpstr].insert(rowitem.id);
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

	parameters->wikidataresults.clear();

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

	if (parameters->mode == compoundsearch) {
		for (size_t i = 0; i < wformula.size(); i++) {
			wformula[i] = addOnesToFormula(wformula[i]);
		}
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

			parameters->wikidataresults[wformula[i]] = 0;

		}

	}

	for (auto& it : formularolelabel) {
		parameters->wikidataresults[it.first] = (int)it.second.size();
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

	prepareToShow(parameters, listoftheoreticalspectra, activefileid);

	emit filterSummaryTable();

	wikidatasearchwidget->setHTML(outhtml.str());

	delete progress;

}


void cMultipleDatasetsTableWidget::searchWikidata() {
	if (!parameters) {
		return;
	}

	if ((parameters->mode != dereplication) && (parameters->mode != compoundsearch)) {
		QMessageBox msgBox;
		QString msg = "This feature is available only in 'Compare Peaklist(s) with Database - MS, LC-MS, MSI' and 'Compound Search - MS, LC-MS, MSI' modes !";
		msgBox.setText(msg);
		msgBox.exec();
		return;
	}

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
				searchWikidataNames();
			}

			if (item.toStdString().compare(items[1].toStdString()) == 0) {
				lastwikioption = 1;
				searchWikidataTaxons();
			}

			if (item.toStdString().compare(items[2].toStdString()) == 0) {
				lastwikioption = 2;
				searchWikidataUseRole();
			}

			if (item.toStdString().compare(items[3].toStdString()) == 0) {
				lastwikioption = 3;
				searchWikidataKeywords();
			}

		}

	}

	wikidatasearchwidget->show();
	wikidatasearchwidget->activateWindow();
	if (wikidatasearchwidget->isMinimized()) {
		wikidatasearchwidget->showNormal();
	}
}


void cMultipleDatasetsTableWidget::searchAIOnline(int querytype, eProvider provider, string endpoint, string key, string model, string prompt, string manualresponse) {
	//resetFilter();

	int iontypecol;
	int formulacol;
	int theoreticalmzcol;

	if (parameters->mode == compoundsearch) {
		iontypecol = 0;
		formulacol = 1;
		theoreticalmzcol = 2;
	}
	else {
		iontypecol = 1;
		formulacol = 2;
		theoreticalmzcol = 3;
	}

	set<string> formulas;
	map<string, cRowItemInfo> formulasmap;
	multimap<double, string> invertedmultimap;
	//map<string, set<int> > scanids;
	//set<string> errorset;
	//QStandardItem* itemid;
	QStandardItem* itemiontype;
	QStandardItem* itemtheoreticalmz;
	//QStandardItem* itemexperimentalint;
	QStandardItem* itemname;
	ostringstream outhtml;

	cRowItemInfo rowitem;
	string tmpstr;

	for (int i = 0; i < proxymodel->rowCount(); i++) {
		//itemid = databasemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, idcol)));
		itemiontype = databasemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, iontypecol)));
		itemtheoreticalmz = databasemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, theoreticalmzcol)));
		//itemexperimentalint = databasemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, experimentalintcol)));
		itemname = databasemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, formulacol)));

		if (/*itemid &&*/ itemiontype && itemtheoreticalmz && /*itemexperimentalint &&*/ itemname) {
			formulas.insert(itemname->text().toStdString());

			rowitem.id = 0; //itemid->text().toInt();
			rowitem.iontype = itemiontype->text().toStdString();
			rowitem.theoreticalmz = itemtheoreticalmz->text().toDouble();
			rowitem.experimentalint = 0; //itemexperimentalint->text().toDouble();

			tmpstr = itemname->text().toStdString() + ", " + rowitem.iontype;

			if (formulasmap.count(tmpstr) == 0) {
				formulasmap[tmpstr] = rowitem;
			}
			//else {
			//	if (formulasmap[tmpstr].id == rowitem.id) {
			//		if (rowitem.experimentalint > formulasmap[tmpstr].experimentalint) {
			//			formulasmap[tmpstr].experimentalint = rowitem.experimentalint;
			//			formulasmap[tmpstr].theoreticalmz = rowitem.theoreticalmz;
			//		}
			//	}
			//}

			//if (scanids.count(tmpstr) == 0) {
			//	set<int> tmpset;
			//	tmpset.insert(rowitem.id);
			//	scanids[tmpstr] = tmpset;
			//}
			//else {
			//	scanids[tmpstr].insert(rowitem.id);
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

	for (auto& it : formulasmap) {
		invertedmultimap.insert(make_pair(it.second.theoreticalmz, it.first));
	}

	parameters->airesults.clear();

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
				parameters->airesults[it.first] = (int)it.second.size();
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
			//				outhtml << parameters->airesults[tmpstr] << " name";
			//				break;
			//			case 1:
			//				outhtml << parameters->airesults[tmpstr] << " organism";
			//				break;
			//			case 2:
			//				outhtml << parameters->airesults[tmpstr] << " biological function";
			//				break;
			//			default:
			//				break;
			//		}

			//		if (parameters->airesults[tmpstr] == 1) {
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
		parameters->airesults.clear();
		delete progress;
		return;
	}

	progress->setValue(100);

	//resetFilter();

	prepareToShow(parameters, listoftheoreticalspectra, activefileid);

	emit filterSummaryTable();

	aisearchwidget->setHTML(outhtml.str());

	if (provider != manual) {
		response->deleteLater();
	}

	delete progress;
}


void cMultipleDatasetsTableWidget::searchAI() {
	if (!parameters) {
		return;
	}

	if ((parameters->mode != dereplication) && (parameters->mode != compoundsearch)) {
		QMessageBox msgBox;
		QString msg = "This feature is available only in 'Compare Peaklist(s) with Database - MS, LC-MS, MSI' and 'Compound Search - MS, LC-MS, MSI' modes !";
		msgBox.setText(msg);
		msgBox.exec();
		return;
	}

	bool repeatsearch = false;
	if (!aisearchwidget->getHTML().empty()) {
		QMessageBox::StandardButton reply;
		reply = QMessageBox::question(this, "Search using AI...", "Search again ?", QMessageBox::Yes | QMessageBox::No);

		if (reply == QMessageBox::Yes) {
			repeatsearch = true;
		}
	}

	if (repeatsearch || aisearchwidget->getHTML().empty()) {

		//resetFilter();

		int iontypecol;
		int formulacol;
		int theoreticalmzcol;

		if (parameters->mode == compoundsearch) {
			iontypecol = 0;
			formulacol = 1;
			theoreticalmzcol = 2;
		}
		else {
			iontypecol = 1;
			formulacol = 2;
			theoreticalmzcol = 3;
		}

		set<string> formulas;
		map<string, cRowItemInfo> formulasmap;
		multimap<double, string> invertedmultimap;
		//map<string, set<int> > scanids;
		//set<string> errorset;
		//QStandardItem* itemid;
		QStandardItem* itemiontype;
		QStandardItem* itemtheoreticalmz;
		//QStandardItem* itemexperimentalint;
		QStandardItem* itemname;
		ostringstream outhtml;

		cRowItemInfo rowitem;
		string tmpstr;

		for (int i = 0; i < proxymodel->rowCount(); i++) {
			//itemid = databasemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, idcol)));
			itemiontype = databasemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, iontypecol)));
			itemtheoreticalmz = databasemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, theoreticalmzcol)));
			//itemexperimentalint = databasemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, experimentalintcol)));
			itemname = databasemodel->itemFromIndex(proxymodel->mapToSource(proxymodel->index(i, formulacol)));

			if (/*itemid &&*/ itemiontype && itemtheoreticalmz && /*itemexperimentalint &&*/ itemname) {
				formulas.insert(itemname->text().toStdString());

				rowitem.id = 0; //itemid->text().toInt();
				rowitem.iontype = itemiontype->text().toStdString();
				rowitem.theoreticalmz = itemtheoreticalmz->text().toDouble();
				rowitem.experimentalint = 0; //itemexperimentalint->text().toDouble();

				tmpstr = itemname->text().toStdString() + ", " + rowitem.iontype;

				if (formulasmap.count(tmpstr) == 0) {
					formulasmap[tmpstr] = rowitem;
				}
				//else {
				//	if (formulasmap[tmpstr].id == rowitem.id) {
				//		if (rowitem.experimentalint > formulasmap[tmpstr].experimentalint) {
				//			formulasmap[tmpstr].experimentalint = rowitem.experimentalint;
				//			formulasmap[tmpstr].theoreticalmz = rowitem.theoreticalmz;
				//		}
				//	}
				//}

				//if (scanids.count(tmpstr) == 0) {
				//	set<int> tmpset;
				//	tmpset.insert(rowitem.id);
				//	scanids[tmpstr] = tmpset;
				//}
				//else {
				//	scanids[tmpstr].insert(rowitem.id);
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
			searchAIOnline(aisettings->getQueryType(), aisettings->getProvider(), aisettings->getEndpoint(), aisettings->getKey(), aisettings->getModel(), aisettings->getPrompt(), aisettings->getManualResponse());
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


void cMultipleDatasetsTableWidget::setColumnSize() {
	for (int i = systemcolumns; i < databasemodel->columnCount(); i++) {
		database->setColumnWidth(i, columnsizespinbox->value());
	}
}


void cMultipleDatasetsTableWidget::resetColumnSize() {
	for (int i = 0; i < databasemodel->columnCount(); i++) {
		database->resizeColumnToContents(i);
	}
}

