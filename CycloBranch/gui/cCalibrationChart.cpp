#include "gui/cCalibrationChart.h"

#include <QHBoxLayout>
//#include <QVBoxLayout>
#include <QPushButton>
#include <QSplitter>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QKeyEvent>
#include <QAction>
#include <QLabel>
#include <QFileDialog>
#include <QMessageBox>
#include <QTableView>
#include <QClipboard>
#include <QProgressDialog>
#include <QTextStream>
#include <QCheckBox>


cCalibrationChart::cCalibrationChart(cGlobalPreferences* globalpreferences, QWidget *parent) {
	this->parent = parent;
	this->globalpreferences = globalpreferences;

	setWindowTitle("Calibration/Metabolic Curve");
	setWindowIcon(QIcon(":/images/icons/features.png"));

	vsplitter = new QSplitter();
	vsplitter->setOrientation(Qt::Vertical);

	chartscene = new cCalibrationChartScene(this);

	menuBar = new QMenuBar(this);
	menuBar->setNativeMenuBar(false);
	menuFile = new QMenu(tr("&File"), this);
	menuView = new QMenu(tr("&View"), this);
	menuHelp = new QMenu(tr("&Help"), this);

	toolbarFile = addToolBar(tr("File"));

	actionExportCSV = new QAction(QIcon(":/images/icons/csv.png"), tr("&Export to CSV"), this);
	actionExportCSV->setShortcut(QKeySequence(Qt::CTRL + Qt::Key_E));
	actionExportCSV->setToolTip("Export to CSV (Ctrl + E)");
	toolbarFile->addAction(actionExportCSV);
	connect(actionExportCSV, SIGNAL(triggered()), this, SLOT(exportToCsv()));

	actionExportSpectrum = new QAction(QIcon(":/images/icons/66.png"), tr("Export Ima&ge"), this);
	actionExportSpectrum->setShortcut(QKeySequence(Qt::CTRL + Qt::Key_G));
	actionExportSpectrum->setToolTip("Export Image (Ctrl + G)");
	toolbarFile->addAction(actionExportSpectrum);
	connect(actionExportSpectrum, SIGNAL(triggered()), this, SLOT(exportScene()));

	actionCloseWindow = new QAction(QIcon(":/images/icons/33.png"), tr("&Close"), this);
	actionCloseWindow->setShortcut(QKeySequence(Qt::Key_Escape));
	actionCloseWindow->setToolTip("Close (Esc)");
	toolbarFile->addAction(actionCloseWindow);
	connect(actionCloseWindow, SIGNAL(triggered()), this, SLOT(closeWindow()));

	toolbarView = addToolBar(tr("View"));

	actionZoomIn = new QAction(QIcon(":/images/icons/83.png"), tr("Zoom &In"), this);
	actionZoomIn->setShortcut(QKeySequence(Qt::CTRL + Qt::Key_Plus));
	actionZoomIn->setToolTip("Zoom In (Ctrl +)");
	toolbarView->addAction(actionZoomIn);
	connect(actionZoomIn, SIGNAL(triggered()), chartscene, SLOT(zoomIn()));

	actionZoomOut = new QAction(QIcon(":/images/icons/82.png"), tr("Zoom &Out"), this);
	actionZoomOut->setShortcut(QKeySequence(Qt::CTRL + Qt::Key_Minus));
	actionZoomOut->setToolTip("Zoom Out (Ctrl -)");
	toolbarView->addAction(actionZoomOut);
	connect(actionZoomOut, SIGNAL(triggered()), chartscene, SLOT(zoomOut()));

	actionZoomReset = new QAction(QIcon(":/images/icons/84.png"), tr("&Reset Zoom"), this);
	actionZoomReset->setShortcut(QKeySequence(Qt::CTRL + Qt::Key_R));
	actionZoomReset->setToolTip("Zoom Reset (Ctrl + R)");
	toolbarView->addAction(actionZoomReset);
	connect(actionZoomReset, SIGNAL(triggered()), chartscene, SLOT(normalSize()));

	toolbarView->addSeparator();

	actionHideLegend = new QAction(QIcon(":/images/icons/80.png"), tr("Hide Legen&d"), this);
	actionHideLegend->setShortcut(QKeySequence(Qt::CTRL + Qt::Key_D));
	actionHideLegend->setToolTip("Hide Legend (Ctrl + D)");
	actionHideLegend->setCheckable(true);
	toolbarView->addAction(actionHideLegend);
	connect(actionHideLegend, SIGNAL(toggled(bool)), this, SLOT(hideLegend(bool)));

	actionHideLabels = new QAction(QIcon(":/images/icons/79.png"), tr("Hide &Labels"), this);
	actionHideLabels->setShortcut(QKeySequence(Qt::CTRL + Qt::Key_L));
	actionHideLabels->setToolTip("Hide Labels (Ctrl + L)");
	actionHideLabels->setCheckable(true);
	toolbarView->addAction(actionHideLabels);
	connect(actionHideLabels, SIGNAL(toggled(bool)), this, SLOT(hideLabels(bool)));

	toolbarHelp = addToolBar(tr("Help"));

	actionHTMLDocumentation = new QAction(QIcon(":/images/icons/3.png"), tr("&HTML Documentation"), this);
	actionHTMLDocumentation->setShortcut(QKeySequence(Qt::Key_F1));
	actionHTMLDocumentation->setToolTip("Show HTML Documentation (F1)");
	toolbarHelp->addAction(actionHTMLDocumentation);
	connect(actionHTMLDocumentation, SIGNAL(triggered()), this, SLOT(showHTMLDocumentation()));

	labelxvalue = new QLabel(tr("Range of X-values: "));

	minxvalue = new QDoubleSpinBox();
	minxvalue->setDecimals(6);
	minxvalue->setRange(0, (double)LLONG_MAX /* 1000000.0 */);
	minxvalue->setSingleStep(1);

	labelseparator = new QLabel(tr("-"));

	maxxvalue = new QDoubleSpinBox();
	maxxvalue->setDecimals(6);
	maxxvalue->setRange(0, (double)LLONG_MAX /* 1000000.0 */);
	maxxvalue->setSingleStep(1);

	setxvalueinterval = new QPushButton("Set");
	setxvalueinterval->setFixedWidth(50);
	connect(setxvalueinterval, SIGNAL(released()), this, SLOT(setXValueInterval()));
	connect(this, SIGNAL(emitXValueInterval(double, double)), chartscene, SLOT(setXValueInterval(double, double)));

	resetxvalueinterval = new QPushButton("Reset");
	resetxvalueinterval->setFixedWidth(50);
	connect(resetxvalueinterval, SIGNAL(released()), chartscene, SLOT(resetXValueInterval()));
	connect(chartscene, SIGNAL(updateXValueInterval(double, double)), this, SLOT(updateXValueInterval(double, double)));

	labelgraphtype = new QLabel(tr("Graph Type: "));

	comboboxgraphtype = new QComboBox();
	comboboxgraphtype->addItem("Calibration Curve");
	comboboxgraphtype->addItem("Metabolic Curve");
	connect(comboboxgraphtype, SIGNAL(currentIndexChanged(int)), this, SLOT(graphTypeChanged(int)));

	hboxgraphtype = new QHBoxLayout();
	hboxgraphtype->addWidget(labelgraphtype);
	hboxgraphtype->addWidget(comboboxgraphtype);

	widgetgraphtype = new QWidget();
	widgetgraphtype->setLayout(hboxgraphtype);

	hboxxvalue = new QHBoxLayout();
	hboxxvalue->addWidget(labelxvalue);
	hboxxvalue->addWidget(minxvalue);
	hboxxvalue->addWidget(labelseparator);
	hboxxvalue->addWidget(maxxvalue);
	hboxxvalue->addSpacing(5);
	hboxxvalue->addWidget(setxvalueinterval);
	hboxxvalue->addSpacing(5);
	hboxxvalue->addWidget(resetxvalueinterval);

	widgetxvalue = new QWidget();
	widgetxvalue->setLayout(hboxxvalue);

	labelitemgraphtype = new QLabel(tr("Graph Item: "));

	comboboxitemgraphtype = new QComboBox();
	comboboxitemgraphtype->addItem("Circle (Average + SD)");
	comboboxitemgraphtype->addItem("Column (Average + SD)");
	comboboxitemgraphtype->addItem("Boxplot (Median-IQR)");
	connect(comboboxitemgraphtype, SIGNAL(currentIndexChanged(int)), this, SLOT(graphItemTypeChanged(int)));

	hboxitemgraphtype = new QHBoxLayout();
	hboxitemgraphtype->addWidget(labelitemgraphtype);
	hboxitemgraphtype->addWidget(comboboxitemgraphtype);

	widgetitemgraphtype = new QWidget();
	widgetitemgraphtype->setLayout(hboxitemgraphtype);

	//labelitemvaluetype = new QLabel(tr("Values Type: "));

	//comboboxitemvaluetype = new QComboBox();
	//comboboxitemvaluetype->addItem("Average");
	//comboboxitemvaluetype->addItem("Median");
	//connect(comboboxitemvaluetype, SIGNAL(currentIndexChanged(int)), this, SLOT(graphValueTypeChanged(int)));

	//hboxitemvaluetype = new QHBoxLayout();
	//hboxitemvaluetype->addWidget(labelitemvaluetype);
	//hboxitemvaluetype->addWidget(comboboxitemvaluetype);

	//widgetitemvaluetype = new QWidget();
	//widgetitemvaluetype->setLayout(hboxitemvaluetype);

	itemsizelabel = new QLabel();
	itemsizelabel->setText("Item Size: ");

	itemsizespinbox = new QSpinBox();
	itemsizespinbox->setRange(5, 100);
	itemsizespinbox->setValue(8);
	itemsizespinbox->setSingleStep(1);
	itemsizespinbox->setToolTip("Define a graph item size.");

	itemsizesetbutton = new QPushButton("Set");
	itemsizesetbutton->setFixedWidth(50);
	connect(itemsizesetbutton, SIGNAL(released()), this, SLOT(setItemSize()));

	itemsizeresetbutton = new QPushButton("Reset");
	itemsizeresetbutton->setFixedWidth(50);
	connect(itemsizeresetbutton, SIGNAL(released()), this, SLOT(resetItemSize()));

	itemsizehboxlayout = new QHBoxLayout();
	itemsizehboxlayout->addWidget(itemsizelabel);
	itemsizehboxlayout->addWidget(itemsizespinbox);
	itemsizehboxlayout->addWidget(itemsizesetbutton);
	itemsizehboxlayout->addWidget(itemsizeresetbutton);

	itemsizewidget = new QWidget();
	itemsizewidget->setLayout(itemsizehboxlayout);

	labelconnectiontype = new QLabel(tr("Connection: "));

	comboboxconnectiontype = new QComboBox();
	comboboxconnectiontype->addItem("None");
	comboboxconnectiontype->addItem("Simple");
	comboboxconnectiontype->addItem("Exponential (Growth)");
	comboboxconnectiontype->addItem("Exponential (Decay)");
	comboboxconnectiontype->addItem("Gompertz (Growth)");
	comboboxconnectiontype->addItem("Gompertz (Decay)");
	comboboxconnectiontype->addItem("Gompertz-Gompertz Difference (Growth and Decay)");
	comboboxconnectiontype->addItem("Linear (Growth)");
	comboboxconnectiontype->addItem("Linear (Decay)");
	connect(comboboxconnectiontype, SIGNAL(currentIndexChanged(int)), this, SLOT(connectionTypeChanged(int)));

	checkboxusecolors = new QCheckBox();
	checkboxusecolors->setToolTip("Use colors for connection lines.");

	hboxconnectiontype = new QHBoxLayout();
	hboxconnectiontype->addWidget(labelconnectiontype);
	hboxconnectiontype->addWidget(comboboxconnectiontype);

	hboxconnectiontype->addWidget(checkboxusecolors);
	connect(checkboxusecolors, SIGNAL(stateChanged(int)), this, SLOT(useColorLinesStateChanged(int)));

	widgetconnectiontype = new QWidget();
	widgetconnectiontype->setLayout(hboxconnectiontype);

	addToolBarBreak();

	toolbarGraph = addToolBar(tr("Graph"));

	//actionMouseXValueSelection = new QAction(QIcon(":/images/icons/64.png"), tr("Mouse X-value Selection Tool"), this);
	//actionMouseXValueSelection->setShortcut(QKeySequence(Qt::CTRL + Qt::Key_T));
	//actionMouseXValueSelection->setToolTip("Mouse X-value Selection Tool (Ctrl + T)");
	//actionMouseXValueSelection->setCheckable(true);
	//actionMouseXValueSelection->setChecked(true);
	//actionMouseXValueSelection->setEnabled(true);
	//toolbarRange->addAction(actionMouseXValueSelection);
	//connect(actionMouseXValueSelection, SIGNAL(toggled(bool)), chartscene, SLOT(enableMouseXValueSelectionTool(bool)));

	toolbarGraph->addWidget(widgetgraphtype);
	toolbarGraph->addWidget(widgetxvalue);
	toolbarGraph->addWidget(widgetitemgraphtype);
	//toolbarGraph->addWidget(widgetitemvaluetype);
	toolbarGraph->addWidget(widgetconnectiontype);
	toolbarGraph->addWidget(itemsizewidget);

	database = new QTableView(this);
	databasemodel = new QStandardItemModel(0, 0, this);
	proxymodel = new cCalibrationChartProxyModel(this);
	proxymodel->setSourceModel(databasemodel);
	proxymodel->setDynamicSortFilter(false);
	database->setModel(proxymodel);
	database->setSortingEnabled(true);
	database->setSelectionBehavior(QAbstractItemView::SelectItems);
	database->setSelectionMode(QAbstractItemView::ContiguousSelection);
	database->setEditTriggers(QAbstractItemView::NoEditTriggers);
	database->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
	database->horizontalHeader()->setSectionsMovable(true);
	//database->verticalHeader()->setDefaultSectionSize(30);

	QList<int> sizes;
	sizes.push_back(400);
	sizes.push_back(200);

	vsplitter->addWidget(chartscene);
	vsplitter->addWidget(database);

	vsplitter->setSizes(sizes);

	setCentralWidget(vsplitter);
	//centralWidget()->setContentsMargins(5, 5, 5, 5);

	menuFile->addAction(actionExportCSV);
	menuFile->addAction(actionExportSpectrum);
	menuFile->addSeparator();
	menuFile->addAction(actionCloseWindow);

	menuView->addAction(actionZoomIn);
	menuView->addAction(actionZoomOut);
	menuView->addAction(actionZoomReset);
	menuView->addSeparator();
	menuView->addAction(actionHideLegend);
	menuView->addAction(actionHideLabels);

	menuHelp->addAction(actionHTMLDocumentation);

	menuBar->addMenu(menuFile);
	menuBar->addMenu(menuView);
	menuBar->addMenu(menuHelp);

	setMenuBar(menuBar);

	resize(defaultwinsizex, defaultwinsizey);

	//applyGlobalPreferences(globalpreferences);
}


cCalibrationChart::~cCalibrationChart() {
	delete labelgraphtype;
	delete comboboxgraphtype;
	delete hboxgraphtype;
	delete widgetgraphtype;

	delete labelxvalue;
	delete minxvalue;
	delete labelseparator;
	delete maxxvalue;
	delete setxvalueinterval;
	delete resetxvalueinterval;
	delete hboxxvalue;
	delete widgetxvalue;

	delete labelitemgraphtype;
	delete comboboxitemgraphtype;
	delete hboxitemgraphtype;
	delete widgetitemgraphtype;

	//delete labelitemvaluetype;
	//delete comboboxitemvaluetype;
	//delete hboxitemvaluetype;
	//delete widgetitemvaluetype;

	delete itemsizelabel;
	delete itemsizespinbox;
	delete itemsizesetbutton;
	delete itemsizeresetbutton;
	delete itemsizehboxlayout;
	delete itemsizewidget;

	delete labelconnectiontype;
	delete comboboxconnectiontype;
	delete checkboxusecolors;
	delete hboxconnectiontype;
	delete widgetconnectiontype;

	delete chartscene;

	delete databasemodel;
	delete proxymodel;
	delete database;

	delete vsplitter;

	delete actionExportCSV;
	delete actionExportSpectrum;
	delete actionCloseWindow;
	delete actionZoomIn;
	delete actionZoomOut;
	delete actionZoomReset;
	delete actionHideLegend;
	delete actionHideLabels;
	//delete actionMouseXValueSelection;
	delete actionHTMLDocumentation;

	delete menuFile;
	delete menuView;
	delete menuHelp;

	delete menuBar;
}


void cCalibrationChart::closeEvent(QCloseEvent *event) {
	hide();
	event->accept();
}


void cCalibrationChart::applyGlobalPreferences(cGlobalPreferences* globalpreferences) {
	if (globalpreferences) {
		if (lastdirexporttocsv.right(4).compare(".csv", Qt::CaseInsensitive) != 0) {
			lastdirexporttocsv = globalpreferences->exportcsvdefaultdir;
		}
	}
}


void cCalibrationChart::setLineParameters(int equationtype, double a, double b, vector<double> xvalues, vector<double> yvalues, vector< vector<double> > medvectory, vector<double> yvaluesmedian, vector<double> yvaluesmedianq1, vector<double> yvaluesmedianq3, vector<double> yvaluesmedianmin, vector<double> yvaluesmedianmax, vector<double> sd) {
	if (chartscene) {
		chartscene->setLineParameters(equationtype, a, b, xvalues, yvalues, medvectory, yvaluesmedian, yvaluesmedianq1, yvaluesmedianq3, yvaluesmedianmin, yvaluesmedianmax, sd);
	}

	deleteTable();
}


void cCalibrationChart::setData(vector<QColor>& calibrationcolorsvalues, vector<double>& xvalues, vector<double>& yvalues, vector< vector<double> >& medvectorx, vector< vector<double> >& medvectory, vector<double>& xmedian, vector<double>& xmedianq1, vector<double>& xmedianq3, vector<double>& xmedianmin, vector<double>& xmedianmax, vector<double>& ymedian, vector<double>& ymedianq1, vector<double>& ymedianq3, vector<double>& ymedianmin, vector<double>& ymedianmax, vector<double>& xsdvalues, vector<double>& ysdvalues, vector<string>& datagroups, vector<QColor>& datacolorvalues, vector<int>& datatimevalues, string& currentselection) {
	if (chartscene) {
		chartscene->setData(calibrationcolorsvalues, xvalues, yvalues, medvectorx, medvectory, xmedian, xmedianq1, xmedianq3, xmedianmin, xmedianmax, ymedian, ymedianq1, ymedianq3, ymedianmin, ymedianmax, xsdvalues, ysdvalues, datagroups, datacolorvalues, datatimevalues, currentselection);
	}
}


void cCalibrationChart::createTable(double a, double b, vector<double>& calibrationxvalues, vector<double>& calibrationyvalues, vector<double>& calibrationymedian, vector<double>& calibrationsd, vector<QColor>& calibrationcolorsvalues, vector<string>& datagroups, vector<double>& dataxvalues, vector<double>& datayvalues, vector<double>& dataxmedian, vector<double>& dataymedian, vector<double>& dataxsdvalues, vector<double>& dataysdvalues, vector<QColor>& datacolorvalues, vector<double>& datadilutionvalues, vector<double>& dataadditionalmultipliervalues, vector<int>& datatimevalues, vector<int>& averagedcalibration, vector<int>& averageddatasets) {
	int currentrow = 0;
	int currentcolumn = 0;
	size_t size;
	string s;
	double value;

	//double avgysd = 0;
	//int avgysdcount = 0;

	databasemodel->setHorizontalHeaderItem(currentcolumn, new QStandardItem());
	databasemodel->horizontalHeaderItem(currentcolumn)->setText("Group Name");
	database->setItemDelegateForColumn(currentcolumn, new QItemDelegate());
	currentcolumn++;

	databasemodel->setHorizontalHeaderItem(currentcolumn, new QStandardItem());
	databasemodel->horizontalHeaderItem(currentcolumn)->setText("Conc. (Avg.)");
	database->setItemDelegateForColumn(currentcolumn, new QItemDelegate());
	currentcolumn++;

	databasemodel->setHorizontalHeaderItem(currentcolumn, new QStandardItem());
	databasemodel->horizontalHeaderItem(currentcolumn)->setText("Conc. (Med.)");
	database->setItemDelegateForColumn(currentcolumn, new QItemDelegate());
	currentcolumn++;

	databasemodel->setHorizontalHeaderItem(currentcolumn, new QStandardItem());
	databasemodel->horizontalHeaderItem(currentcolumn)->setText("Conc. (Std. Dev.)");
	database->setItemDelegateForColumn(currentcolumn, new QItemDelegate());
	currentcolumn++;

	databasemodel->setHorizontalHeaderItem(currentcolumn, new QStandardItem());
	databasemodel->horizontalHeaderItem(currentcolumn)->setText("Peak Area (Avg.)");
	database->setItemDelegateForColumn(currentcolumn, new QItemDelegate());
	currentcolumn++;

	databasemodel->setHorizontalHeaderItem(currentcolumn, new QStandardItem());
	databasemodel->horizontalHeaderItem(currentcolumn)->setText("Peak Area (Med.)");
	database->setItemDelegateForColumn(currentcolumn, new QItemDelegate());
	currentcolumn++;

	databasemodel->setHorizontalHeaderItem(currentcolumn, new QStandardItem());
	databasemodel->horizontalHeaderItem(currentcolumn)->setText("Peak Area (Std. Dev.)");
	database->setItemDelegateForColumn(currentcolumn, new QItemDelegate());
	currentcolumn++;

	databasemodel->setHorizontalHeaderItem(currentcolumn, new QStandardItem());
	databasemodel->horizontalHeaderItem(currentcolumn)->setText("Peak Area (Std. Dev. [%])");
	database->setItemDelegateForColumn(currentcolumn, new QItemDelegate());
	currentcolumn++;

	databasemodel->setHorizontalHeaderItem(currentcolumn, new QStandardItem());
	databasemodel->horizontalHeaderItem(currentcolumn)->setText("Datasets Averaged");
	database->setItemDelegateForColumn(currentcolumn, new QItemDelegate());
	currentcolumn++;

	databasemodel->setHorizontalHeaderItem(currentcolumn, new QStandardItem());
	databasemodel->horizontalHeaderItem(currentcolumn)->setText("Recovery [%]");
	database->setItemDelegateForColumn(currentcolumn, new QItemDelegate());
	currentcolumn++;

	databasemodel->setHorizontalHeaderItem(currentcolumn, new QStandardItem());
	databasemodel->horizontalHeaderItem(currentcolumn)->setText("Dilution Factor");
	database->setItemDelegateForColumn(currentcolumn, new QItemDelegate());
	currentcolumn++;

	databasemodel->setHorizontalHeaderItem(currentcolumn, new QStandardItem());
	databasemodel->horizontalHeaderItem(currentcolumn)->setText("Additional Multiplier");
	database->setItemDelegateForColumn(currentcolumn, new QItemDelegate());
	currentcolumn++;

	databasemodel->setHorizontalHeaderItem(currentcolumn, new QStandardItem());
	databasemodel->horizontalHeaderItem(currentcolumn)->setText("Sample Collection Time");
	database->setItemDelegateForColumn(currentcolumn, new QItemDelegate());
	currentcolumn++;

	databasemodel->setHorizontalHeaderItem(currentcolumn, new QStandardItem());
	databasemodel->horizontalHeaderItem(currentcolumn)->setText("Color");
	database->setItemDelegateForColumn(currentcolumn, new QItemDelegate());
	currentcolumn++;

	size = calibrationxvalues.size();
	for (size_t i = 0; i < size; i++) {
		currentrow = databasemodel->rowCount();
		databasemodel->insertRow(currentrow);

		currentcolumn = 0;

		s = "Calib. ";
		s += to_string(calibrationxvalues[i]);
		databasemodel->setItem(currentrow, currentcolumn, new QStandardItem());
		databasemodel->item(currentrow, currentcolumn)->setText(s.c_str());
		currentcolumn++;

		if (a != 0) {
			value = (calibrationyvalues[i] - b) / a;
		}
		else {
			value = 0;
		}
		databasemodel->setItem(currentrow, currentcolumn, new QStandardItem());
		databasemodel->item(currentrow, currentcolumn)->setData(QVariant::fromValue(cropPrecisionToSixDecimalsByteArray(value)), Qt::DisplayRole);
		currentcolumn++;

		if (a != 0) {
			value = (calibrationymedian[i] - b) / a;
		}
		else {
			value = 0;
		}
		databasemodel->setItem(currentrow, currentcolumn, new QStandardItem());
		databasemodel->item(currentrow, currentcolumn)->setData(QVariant::fromValue(cropPrecisionToSixDecimalsByteArray(value)), Qt::DisplayRole);
		currentcolumn++;

		if (a != 0) {
			value = (calibrationsd[i] - b) / a;
		}
		else {
			value = 0;
		}
		databasemodel->setItem(currentrow, currentcolumn, new QStandardItem());
		databasemodel->item(currentrow, currentcolumn)->setData(QVariant::fromValue(cropPrecisionToSixDecimalsByteArray(value)), Qt::DisplayRole);
		currentcolumn++;

		value = calibrationyvalues[i];
		databasemodel->setItem(currentrow, currentcolumn, new QStandardItem());
		databasemodel->item(currentrow, currentcolumn)->setData(QVariant::fromValue(cropPrecisionToSixDecimalsByteArray(value)), Qt::DisplayRole);
		currentcolumn++;

		value = calibrationymedian[i];
		databasemodel->setItem(currentrow, currentcolumn, new QStandardItem());
		databasemodel->item(currentrow, currentcolumn)->setData(QVariant::fromValue(cropPrecisionToSixDecimalsByteArray(value)), Qt::DisplayRole);
		currentcolumn++;

		value = calibrationsd[i];
		databasemodel->setItem(currentrow, currentcolumn, new QStandardItem());
		databasemodel->item(currentrow, currentcolumn)->setData(QVariant::fromValue(cropPrecisionToSixDecimalsByteArray(value)), Qt::DisplayRole);
		currentcolumn++;

		if (calibrationyvalues[i] != 0) {
			value = calibrationsd[i] / calibrationyvalues[i] * 100.0;
			databasemodel->setItem(currentrow, currentcolumn, new QStandardItem());
			databasemodel->item(currentrow, currentcolumn)->setData(QVariant::fromValue(cropPrecisionToSixDecimalsByteArray(value)), Qt::DisplayRole);
		}
		else {
			databasemodel->setItem(currentrow, currentcolumn, new QStandardItem());
			databasemodel->item(currentrow, currentcolumn)->setText("N/A");
		}
		currentcolumn++;

		value = averagedcalibration[i];
		databasemodel->setItem(currentrow, currentcolumn, new QStandardItem());
		databasemodel->item(currentrow, currentcolumn)->setData(QVariant::fromValue(cropDecimalsByteArray(value)), Qt::DisplayRole);
		currentcolumn++;

		if ((a != 0) && (calibrationxvalues[i] != 0)) {
			value = ((calibrationyvalues[i] - b) / a) / calibrationxvalues[i] * 100.0;
			databasemodel->setItem(currentrow, currentcolumn, new QStandardItem());
			databasemodel->item(currentrow, currentcolumn)->setData(QVariant::fromValue(cropPrecisionToSixDecimalsByteArray(value)), Qt::DisplayRole);
		}
		else {
			databasemodel->setItem(currentrow, currentcolumn, new QStandardItem());
			databasemodel->item(currentrow, currentcolumn)->setText("N/A");
		}
		currentcolumn++;

		databasemodel->setItem(currentrow, currentcolumn, new QStandardItem());
		currentcolumn++;

		databasemodel->setItem(currentrow, currentcolumn, new QStandardItem());
		currentcolumn++;

		databasemodel->setItem(currentrow, currentcolumn, new QStandardItem());
		currentcolumn++;

		databasemodel->setItem(currentrow, currentcolumn, new QStandardItem());
		databasemodel->item(currentrow, currentcolumn)->setBackground(QBrush(calibrationcolorsvalues[i]));
		currentcolumn++;
	}

	size = dataxvalues.size();
	for (size_t i = 0; i < size; i++) {
		currentrow = databasemodel->rowCount();
		databasemodel->insertRow(currentrow);

		currentcolumn = 0;

		s = datagroups[i];
		databasemodel->setItem(currentrow, currentcolumn, new QStandardItem());
		databasemodel->item(currentrow, currentcolumn)->setText(s.c_str());
		currentcolumn++;

		value = dataxvalues[i];
		databasemodel->setItem(currentrow, currentcolumn, new QStandardItem());
		databasemodel->item(currentrow, currentcolumn)->setData(QVariant::fromValue(cropPrecisionToSixDecimalsByteArray(value)), Qt::DisplayRole);
		currentcolumn++;

		value = dataxmedian[i];
		databasemodel->setItem(currentrow, currentcolumn, new QStandardItem());
		databasemodel->item(currentrow, currentcolumn)->setData(QVariant::fromValue(cropPrecisionToSixDecimalsByteArray(value)), Qt::DisplayRole);
		currentcolumn++;

		value = dataxsdvalues[i];
		databasemodel->setItem(currentrow, currentcolumn, new QStandardItem());
		databasemodel->item(currentrow, currentcolumn)->setData(QVariant::fromValue(cropPrecisionToSixDecimalsByteArray(value)), Qt::DisplayRole);
		currentcolumn++;

		value = datayvalues[i];
		databasemodel->setItem(currentrow, currentcolumn, new QStandardItem());
		databasemodel->item(currentrow, currentcolumn)->setData(QVariant::fromValue(cropPrecisionToSixDecimalsByteArray(value)), Qt::DisplayRole);
		currentcolumn++;

		value = dataymedian[i];
		databasemodel->setItem(currentrow, currentcolumn, new QStandardItem());
		databasemodel->item(currentrow, currentcolumn)->setData(QVariant::fromValue(cropPrecisionToSixDecimalsByteArray(value)), Qt::DisplayRole);
		currentcolumn++;

		value = dataysdvalues[i];
		databasemodel->setItem(currentrow, currentcolumn, new QStandardItem());
		databasemodel->item(currentrow, currentcolumn)->setData(QVariant::fromValue(cropPrecisionToSixDecimalsByteArray(value)), Qt::DisplayRole);
		currentcolumn++;

		if (datayvalues[i] != 0) {
			value = dataysdvalues[i] / datayvalues[i] * 100.0;
			databasemodel->setItem(currentrow, currentcolumn, new QStandardItem());
			databasemodel->item(currentrow, currentcolumn)->setData(QVariant::fromValue(cropPrecisionToSixDecimalsByteArray(value)), Qt::DisplayRole);

			//avgysd += value;
			//avgysdcount++;
		}
		else {
			databasemodel->setItem(currentrow, currentcolumn, new QStandardItem());
			databasemodel->item(currentrow, currentcolumn)->setText("N/A");
		}
		currentcolumn++;

		value = averageddatasets[i];
		databasemodel->setItem(currentrow, currentcolumn, new QStandardItem());
		databasemodel->item(currentrow, currentcolumn)->setData(QVariant::fromValue(cropDecimalsByteArray(value)), Qt::DisplayRole);
		currentcolumn++;

		databasemodel->setItem(currentrow, currentcolumn, new QStandardItem());
		currentcolumn++;

		databasemodel->setItem(currentrow, currentcolumn, new QStandardItem());
		if (datadilutionvalues[i] != -1) {
			databasemodel->item(currentrow, currentcolumn)->setData(QVariant::fromValue(cropPrecisionToSixDecimalsByteArray(datadilutionvalues[i])), Qt::DisplayRole);
		}
		else {
			databasemodel->item(currentrow, currentcolumn)->setText("N/A");
		}
		currentcolumn++;

		databasemodel->setItem(currentrow, currentcolumn, new QStandardItem());
		if (dataadditionalmultipliervalues[i] != -1) {
			databasemodel->item(currentrow, currentcolumn)->setData(QVariant::fromValue(cropPrecisionToSixDecimalsByteArray(dataadditionalmultipliervalues[i])), Qt::DisplayRole);
		}
		else {
			databasemodel->item(currentrow, currentcolumn)->setText("N/A");
		}
		currentcolumn++;

		databasemodel->setItem(currentrow, currentcolumn, new QStandardItem());
		if (datatimevalues[i] != -1) {
			databasemodel->item(currentrow, currentcolumn)->setData(QVariant::fromValue(datatimevalues[i]), Qt::DisplayRole);
		}
		else {
			databasemodel->item(currentrow, currentcolumn)->setText("N/A");
		}
		currentcolumn++;

		databasemodel->setItem(currentrow, currentcolumn, new QStandardItem());
		databasemodel->item(currentrow, currentcolumn)->setBackground(QBrush(datacolorvalues[i]));
		currentcolumn++;
	}

	for (int i = 0; i < databasemodel->columnCount(); i++) {
		database->resizeColumnToContents(i);
	}

	//if (avgysdcount > 0) {
	//	avgysd /= (double)avgysdcount;
	//}

	//cout << endl << avgysd << " " << avgysdcount << endl;
}


void cCalibrationChart::deleteTable() {
	for (int i = 0; i < databasemodel->columnCount(); i++) {
		if (database->itemDelegateForColumn(i)) {
			delete database->itemDelegateForColumn(i);
		}
	}
	databasemodel->clear();
}


void cCalibrationChart::switchToCalibrationCurve() {
	comboboxgraphtype->setCurrentIndex(0);
	comboboxitemgraphtype->setCurrentIndex(0);
	comboboxconnectiontype->setCurrentIndex(0);
	checkboxusecolors->setChecked(false);
}


void cCalibrationChart::switchToMetabolicCurve() {
	comboboxgraphtype->setCurrentIndex(1);
	comboboxitemgraphtype->setCurrentIndex(1);
	comboboxconnectiontype->setCurrentIndex(1);
	checkboxusecolors->setChecked(true);
}


void cCalibrationChart::keyPressEvent(QKeyEvent *event) {
	if ((event->key() == Qt::Key_Enter) || (event->key() == Qt::Key_Return)) {
		if (minxvalue->hasFocus() || maxxvalue->hasFocus() || setxvalueinterval->hasFocus()) {
			setXValueInterval();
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


void cCalibrationChart::exportToCsv() {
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


void cCalibrationChart::updateXValueInterval(double minxvalue, double maxxvalue) {
	this->minxvalue->setValue(minxvalue);
	this->maxxvalue->setValue(maxxvalue);
}


void cCalibrationChart::setXValueInterval() {
	emit emitXValueInterval(minxvalue->value(), maxxvalue->value());
}


void cCalibrationChart::graphTypeChanged(int type) {
	double value;

	if (type == 0) {
		value = chartscene->getMaximumConcentration();
		if (value == 0) {
			value = 1000;
		}
	}
	else {
		value = (double)chartscene->getMaximumCollectionTime();
		if (value == 0) {
			value = 240;
		}
	}

	updateXValueInterval(0, value);

	setXValueInterval();

	chartscene->setGraphType(type);
}


void cCalibrationChart::graphItemTypeChanged(int type) {
	// the order must be kept
	chartscene->setGraphItemType(type);
	itemsizespinbox->setValue(chartscene->getItemSize());
	setItemSize();
}

/*
void cCalibrationChart::graphValueTypeChanged(int type) {
	chartscene->setGraphValueType(type);
}
*/

void cCalibrationChart::connectionTypeChanged(int type) {
	chartscene->setConnectionType(type);
}


void cCalibrationChart::useColorLinesStateChanged(int state) {
	chartscene->setLineColorState(state);
}


void cCalibrationChart::exportScene() {
	QString currentdir = "./";
	if (globalpreferences) {
		currentdir = globalpreferences->exportimagedefaultdir;
	}

	#if OS_TYPE == WIN
		QString filename = QFileDialog::getSaveFileName(this, tr("Export Image..."), currentdir, "PDF Files (*.pdf);; PS Files (*.ps);; PNG Files (*.png);; SVG Files (*.svg)");
	#else
		QString filename = QFileDialog::getSaveFileName(this, tr("Export Image..."), currentdir, "PDF Files (*.pdf);; PNG Files (*.png);; SVG Files (*.svg)");
	#endif
	if (!filename.isEmpty()) {
		regex rx;
		bool selected = false;

		rx = ".+\\.pdf$";
		if (!selected && (regex_search(filename.toStdString(), rx))) {
			chartscene->exportToPDF(filename, false);
			selected = true;
		}

		#if OS_TYPE == WIN
			rx = ".+\\.ps$";
			if (!selected && (regex_search(filename.toStdString(), rx))) {
				chartscene->exportToPDF(filename, true);
				selected = true;
			}
		#endif

		rx = ".+\\.png$";
		if (!selected && (regex_search(filename.toStdString(), rx))) {
			chartscene->exportToPNG(filename);
			selected = true;
		}

		rx = ".+\\.svg$";
		if (!selected && (regex_search(filename.toStdString(), rx))) {
			chartscene->exportToSVG(filename);
			selected = true;
		}

		if (!selected) {
			QMessageBox msgBox;
			QString errstr = "Unsupported file format.";
			msgBox.setText(errstr);
			msgBox.exec();
		}
	}
}


void cCalibrationChart::hideLegend(bool state) {
	chartscene->hideLegend(state);
}


void cCalibrationChart::hideLabels(bool state) {
	chartscene->hideLabels(state);
}


void cCalibrationChart::showHTMLDocumentation() {
	#if OS_TYPE == WIN
		QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo("docs/html/annotatedfeatures.html").absoluteFilePath()));
	#else
		QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(installdir + "docs/html/annotatedfeatures.html").absoluteFilePath()));
	#endif
}


void cCalibrationChart::closeWindow() {
	hide();
}


void cCalibrationChart::setItemSize() {
	chartscene->setItemSize(itemsizespinbox->value());
}


void cCalibrationChart::resetItemSize() {
	if (comboboxitemgraphtype->currentIndex() == 0) {
		itemsizespinbox->setValue(8);
	}
	else {
		itemsizespinbox->setValue(16);
	}
	setItemSize();
}


