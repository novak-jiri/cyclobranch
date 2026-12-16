/**
	\file cCalibrationChart.h
	\brief Calibration chart.
*/


#ifndef _CCALIBRATIONCHART_H
#define _CCALIBRATIONCHART_H

#include <QWidget>
#include <QDesktopServices>
#include <QToolBar>
#include <QMenuBar>
#include <QMenu>
#include <QUrl>
#include <QFileInfo>
#include <QMainWindow>
#include <QStandardItemModel>
#include <QStandardItem>
#include <QHeaderView>
#include <QItemDelegate>
#include <QApplication>
#include "core/cGlobalPreferences.h"
#include "gui/cCalibrationChartScene.h"
#include "gui/cEventFilter.h"
#include "gui/cCalibrationChartProxyModel.h"


// forward declaration
class QHBoxLayout;
//class QVBoxLayout;
class QPushButton;
class QSplitter;
class QSpinBox;
class QDoubleSpinBox;
class QAction;
class QLabel;
class QTableView;
class QCheckBox;


/**
	\brief Calibration chart.
*/
class cCalibrationChart : public QMainWindow
{
	Q_OBJECT

public:


	/**
		\brief The constructor.
		\param globalpreferences global preferences of the application
		\param parent pointer to a parent widget
	*/
	cCalibrationChart(cGlobalPreferences* globalpreferences, QWidget *parent);


	/**
		\brief The destructor.
	*/ 
	~cCalibrationChart();


	/**
		\brief Handle the window close event.
		\param event pointer to QCloseEvent
	*/ 
	void closeEvent(QCloseEvent *event);


	/**
		\brief Apply new global preferences.
		\param globalpreferences global preferences of the application
	*/
	void applyGlobalPreferences(cGlobalPreferences* globalpreferences);


	/**
		\brief Set parameters of calibration curve.
		\param equationtype 0 (y = a*x), 1 (y = a*x + b), 2 (manual mode)
		\param a a
		\param b b
		\param xvalues x coordinates of points (average)
		\param yvalues y coordinates of points (average)
		\param medvectory data points used for the median calculation
		\param yvaluesmedian y coordinates of points (median)
		\param yvaluesmedianq1 y coordinates of points (median)
		\param yvaluesmedianq3 y coordinates of points (median)
		\param yvaluesmedianmin y coordinates of points (median)
		\param yvaluesmedianmax y coordinates of points (median)
		\param sd standard deviation of y values
	*/
	void setLineParameters(int equationtype, double a, double b, vector<double> xvalues, vector<double> yvalues, vector< vector<double> > medvectory, vector<double> yvaluesmedian, vector<double> yvaluesmedianq1, vector<double> yvaluesmedianq3, vector<double> yvaluesmedianmin, vector<double> yvaluesmedianmax, vector<double> sd);


	/**
		\brief Set data points.
		\param calibrationcolorsvalues vector of colors corresponding to the calibration points
		\param xvalues x coordinates of points (average)
		\param yvalues y coordinates of points (average)
		\param medvectorx data points used for the median calculation
		\param medvectory data points used for the median calculation
		\param xmedian x coordinates of points (median)
		\param xmedianq1 x coordinates of points (median)
		\param xmedianq3 x coordinates of points (median)
		\param xmedianmin x coordinates of points (median)
		\param xmedianmax x coordinates of points (median)
		\param ymedian y coordinates of points (median)
		\param ymedianq1 y coordinates of points (median)
		\param ymedianq3 y coordinates of points (median)
		\param ymedianmin y coordinates of points (median)
		\param ymedianmax y coordinates of points (median)
		\param xsdvalues standard deviation of x values
		\param ysdvalues standard deviation of y values
		\param datagroups vector of group names
		\param datacolorvalues vector of colors corresponding to the groups
		\param datatimevalues data collection times corresponding the groups
		\param currentselection a string representing a list of selected ions
	*/
	void setData(vector<QColor>& calibrationcolorsvalues, vector<double>& xvalues, vector<double>& yvalues, vector< vector<double> >& medvectorx, vector< vector<double> >& medvectory, vector<double>& xmedian, vector<double>& xmedianq1, vector<double>& xmedianq3, vector<double>& xmedianmin, vector<double>& xmedianmax, vector<double>& ymedian, vector<double>& ymedianq1, vector<double>& ymedianq3, vector<double>& ymedianmin, vector<double>& ymedianmax, vector<double>& xsdvalues, vector<double>& ysdvalues, vector<string>& datagroups, vector<QColor>& datacolorvalues, vector<int>& datatimevalues, string& currentselection);


	/**
		\brief Create the table content.
		\param a a
		\param b b
		\param calibrationxvalues x coordinates of calibration points
		\param calibrationyvalues y coordinates of calibration points (average)
		\param calibrationymedian y coordinates of calibration points (median)
		\param calibrationsd standard deviation of y values of calibration points
		\param calibrationcolorsvalues vector of colors corresponding to the calibration points
		\param datagroups names of groups of data points
		\param dataxvalues x coordinates of data points (average)
		\param datayvalues y coordinates of data points (average)
		\param dataxmedian x coordinates of data points (median)
		\param dataymedian y coordinates of data points (median)
		\param dataxsdvalues standard deviation of x values of data points
		\param dataysdvalues standard deviation of y values of data points
		\param datacolorvalues vector of colors corresponding to the groups
		\param datadilutionvalues dilution factors corresponding to the groups
		\param dataadditionalmultipliervalues additional multipliers corresponding to the groups
		\param datatimevalues data collection times corresponding to the groups
		\param averagedcalibration number of calibration datasets averaged
		\param averageddatasets number of datasets averaged
	*/
	void createTable(double a, double b, vector<double>& calibrationxvalues, vector<double>& calibrationyvalues, vector<double>& calibrationymedian, vector<double>& calibrationsd, vector<QColor>& calibrationcolorsvalues, vector<string>& datagroups, vector<double>& dataxvalues, vector<double>& datayvalues, vector<double>& dataxmedian, vector<double>& dataymedian, vector<double>& dataxsdvalues, vector<double>& dataysdvalues, vector<QColor>& datacolorvalues, vector<double>& datadilutionvalues, vector<double>& dataadditionalmultipliervalues, vector<int>& datatimevalues, vector<int>& averagedcalibration, vector<int>& averageddatasets);


	/**
		\brief Delete the table content.
	*/
	void deleteTable();


	/**
		\brief Switch view to the calibration curve.
	*/
	void switchToCalibrationCurve();


	/**
		\brief Switch view to the metabolic curve.
	*/
	void switchToMetabolicCurve();


protected:


	/**
		\brief Handle a key press event.
		\param event pointer to QKeyEvent
	*/ 
	void keyPressEvent(QKeyEvent *event);


private:

	cGlobalPreferences* globalpreferences;
	QWidget* parent;

	QMenuBar* menuBar;
	QMenu* menuFile;
	QMenu* menuView;
	QMenu* menuHelp;

	QToolBar* toolbarFile;
	QToolBar* toolbarView;
	QToolBar* toolbarHelp;
	QToolBar* toolbarGraph;

	QAction* actionExportCSV;
	QAction* actionExportSpectrum;
	QAction* actionCloseWindow;
	QAction* actionZoomIn;
	QAction* actionZoomOut;
	QAction* actionZoomReset;
	QAction* actionHideLegend;
	QAction* actionHideLabels;
	//QAction* actionMouseXValueSelection;
	QAction* actionHTMLDocumentation;

	QWidget* widgetgraphtype;
	QHBoxLayout* hboxgraphtype;
	QLabel* labelgraphtype;
	QComboBox* comboboxgraphtype;

	QWidget* widgetxvalue;
	QHBoxLayout* hboxxvalue;
	QLabel* labelxvalue;
	QDoubleSpinBox* minxvalue;
	QLabel* labelseparator;
	QDoubleSpinBox* maxxvalue;
	QPushButton* setxvalueinterval;
	QPushButton* resetxvalueinterval;

	QWidget* widgetitemgraphtype;
	QHBoxLayout* hboxitemgraphtype;
	QLabel* labelitemgraphtype;
	QComboBox* comboboxitemgraphtype;

	//QWidget* widgetitemvaluetype;
	//QHBoxLayout* hboxitemvaluetype;
	//QLabel* labelitemvaluetype;
	//QComboBox* comboboxitemvaluetype;

	QLabel* itemsizelabel;
	QSpinBox* itemsizespinbox;
	QPushButton* itemsizesetbutton;
	QPushButton* itemsizeresetbutton;
	QHBoxLayout* itemsizehboxlayout;
	QWidget* itemsizewidget;

	QWidget* widgetconnectiontype;
	QHBoxLayout* hboxconnectiontype;
	QLabel* labelconnectiontype;
	QComboBox* comboboxconnectiontype;
	QCheckBox* checkboxusecolors;

	cCalibrationChartScene* chartscene;

	QTableView* database;
	QStandardItemModel* databasemodel;
	cCalibrationChartProxyModel* proxymodel;

	QSplitter* vsplitter;

	QString lastdirexporttocsv;

signals:


	/**
		\brief The signal is emitted when the range of x value is changed.
		\param minxvalue a minimum threshold of x value
		\param maxxvalue a maximum threshold of x value
	*/ 
	void emitXValueInterval(double minxvalue, double maxxvalue);


private slots:


	void exportToCsv();


	void updateXValueInterval(double minxvalue, double maxxvalue);


	void setXValueInterval();


	void graphTypeChanged(int type);


	void graphItemTypeChanged(int type);


	//void graphValueTypeChanged(int type);


	void connectionTypeChanged(int type);


	void useColorLinesStateChanged(int state);


	void exportScene();


	void hideLegend(bool state);


	void hideLabels(bool state);


	void showHTMLDocumentation();


	void closeWindow();


	void setItemSize();


	void resetItemSize();

};

#endif

