/**
	\file cCalibrationChartScene.h
	\brief Calibration chart scene.
*/


#ifndef _CCALIBRATIONCHARTSCENE_H
#define _CCALIBRATIONCHARTSCENE_H

#include <iostream>
#include <cmath>
#include <deque>
#include <QWidget>
#include <QGraphicsView>
#include <QRectF>

#include "core/utilities.h"


using namespace std;


// forward declaration
class QPaintEvent;
class QGraphicsScene;
class QMatrix;
class QGraphicsItemGroup;
class QGraphicsRectItem;
class QGraphicsSimpleTextItem;


/**
	\brief Calculate the coefficient of determination R^2.
	\param a a
	\param b b
	\param xvalues x coordinates of points
	\param yvalues y coordinates of points
	\retval double R^2
*/
double calculateR2Value(double a, double b, vector<double> xvalues, vector<double> yvalues);


/**
	\brief Calculate limit of detection.
	\param a a
	\param xvalues x coordinates of points
	\param yvalues y coordinates of points
	\retval double limit of detection
*/
double calculateLOD(double a, vector<double> xvalues, vector<double> yvalues);


/**
	\brief Calculate limit of quantitation.
	\param a a
	\param xvalues x coordinates of points
	\param yvalues y coordinates of points
	\retval double limit of quantitation
*/
double calculateLOQ(double a, vector<double> xvalues, vector<double> yvalues);


/**
	\brief Compute value of an exponential function.
	\param x x value
	\param a parameter a
	\param b parameter b
	\retval double y value
*/
double computeExpGrowthDecay(double x, double a, double b);


/**
	\brief Compute value of a linear function.
	\param x x value
	\param a parameter a
	\param b parameter b
	\retval double y value
*/
double computeLinear(double x, double a, double b);


/**
	\brief Compute value of Gompertz function.
	\param x x value
	\param a parameter a
	\param b parameter b
	\param c parameter c
	\retval double y value
*/
double computeGompertz(double x, double a, double b, double c);


/**
	\brief Compute difference of two Gompertz functions.
	\param x x value
	\param a1 parameter a1
	\param b1 parameter b1
	\param c1 parameter c1
	\param a2 parameter a2
	\param b2 parameter b2
	\param c2 parameter c2
	\retval double y value
*/
double computeGompertzDiff(double x, double a1, double b1, double c1, double a2, double b2, double c2);


/**
	\brief Compute least square error value of Gompertz function.
	\param xvalues x coordinates of points
	\param yvalues y coordinates of points
	\param a parameter a
	\param b parameter b
	\param c parameter c
	\retval double error value
*/
double computeGompertzError(vector<double>& xvalues, vector<double>& yvalues, double a, double b, double c);


/**
	\brief Compute least square error value of Gompertz function.
	\param xvalues x coordinates of points
	\param yvalues y coordinates of points
	\param a1 parameter a1
	\param b1 parameter b1
	\param c1 parameter c1
	\param a2 parameter a2
	\param b2 parameter b2
	\param c2 parameter c2
	\retval double error value
*/
double computeGompertzDiffError(vector<double>& xvalues, vector<double>& yvalues, double a1, double b1, double c1, double a2, double b2, double c2);


/**
	\brief Compute the second derivation of Gompertz function.
	\param x x value
	\param a parameter a
	\param b parameter b
	\param c parameter c
	\retval double y value
*/
double computeGompertzSecondDerivation(double x, double a, double b, double c);


/**
	\brief Compute the second derivation of the difference of two Gompertz functions.
	\param x x value
	\param a1 parameter a1
	\param b1 parameter b1
	\param c1 parameter c1
	\param a2 parameter a2
	\param b2 parameter b2
	\param c2 parameter c2
	\retval double y value
*/
double computeGompertzSecondDerivationDiff(double x, double a1, double b1, double c1, double a2, double b2, double c2);


/**
	\brief The implementation of an isotopic pattern simulator (graphics).
*/
class cCalibrationChartScene : public QGraphicsView
{
	Q_OBJECT

public:


	/**
		\brief The constructor.
		\param parent pointer to a parent widget
	*/ 
	cCalibrationChartScene(QWidget* parent = 0);


	/**
		\brief The destructor.
	*/ 
	~cCalibrationChartScene();


	/**
		\brief Initialize the widget.
	*/ 
	void initialize();


	/**
		\brief Export spectrum scene into a PDF or a PS file.
		\param filename filename
		\param postscript if true then PS file is generated instead of PDF
	*/ 
	void exportToPDF(QString filename, bool postscript);


	/**
		\brief Export spectrum scene into a SVG file.
		\param filename filename
	*/ 
	void exportToSVG(QString filename);


	/**
		\brief Export spectrum scene into a PNG file.
		\param filename filename
	*/ 
	void exportToPNG(QString filename);


	/**
		\brief Hide legend.
		\param state state of legend
	*/
	void hideLegend(bool state);


	/**
		\brief Hide labels.
		\param state state of labels
	*/
	void hideLabels(bool state);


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
		\brief Set parameters of calibration curve.
		\param calibrationcolorsvalues vector of colors corresponding to the calibration points
		\param datax x coordinates of data points (average)
		\param datay y coordinates of data points (average)
		\param medvectorx data points used for the median calculation
		\param medvectory data points used for the median calculation
		\param dataxmedian x coordinates of data points (median)
		\param dataxmedianq1 x coordinates of data points (median)
		\param dataxmedianq3 x coordinates of data points (median)
		\param dataxmedianmin x coordinates of data points (median)
		\param dataxmedianmax x coordinates of data points (median)
		\param dataymedian y coordinates of data points (median)
		\param dataymedianq1 y coordinates of data points (median)
		\param dataymedianq3 y coordinates of data points (median)
		\param dataymedianmin y coordinates of data points (median)
		\param dataymedianmax y coordinates of data points (median)
		\param dataxsd standard deviation of x values
		\param dataysd standard deviation of y values
		\param datagroups vector of group names
		\param datacolorvalues vector of colors corresponding to the groups
		\param datatimevalues data collection times corresponding the groups
		\param currentselection a string representing a list of selected ions
	*/
	void setData(vector<QColor>& calibrationcolorsvalues, vector<double>& datax, vector<double>& datay, vector< vector<double> >& medvectorx, vector< vector<double> >& medvectory, vector<double>& dataxmedian, vector<double>& dataxmedianq1, vector<double>& dataxmedianq3, vector<double>& dataxmedianmin, vector<double>& dataxmedianmax, vector<double>& dataymedian, vector<double>& dataymedianq1, vector<double>& dataymedianq3, vector<double>& dataymedianmin, vector<double>& dataymedianmax, vector<double>& dataxsd, vector<double>& dataysd, vector<string>& datagroups, vector<QColor>& datacolorvalues, vector<int>& datatimevalues, string& currentselection);


	/**
		\brief Set graph type.
		\param type graph type
	*/
	void setGraphType(int type);


	/**
		\brief Set graph item type.
		\param type graph item type
	*/
	void setGraphItemType(int type);


	// void setGraphValueType(int type);

	
	/**
		\brief Set graph connection type.
		\param type graph connection type
	*/
	void setConnectionType(int type);


	/**
		\brief Set line color state.
		\param state line color state
	*/
	void setLineColorState(int state);


	/**
		\brief Set item size.
		\param size size of an item in the graph
	*/
	void setItemSize(int size);


	/**
		\brief Get item size.
		\retval size of an item in the graph
	*/
	int getItemSize();


	/**
		\brief Get the maximum concentration.
		\retval double maximum concentration
	*/
	double getMaximumConcentration();


	/**
		\brief Get the maximum collection time.
		\retval int maximum value of collection time
	*/
	int getMaximumCollectionTime();


	/**
		\brief Calculate parameters of exponential function.
		\param xyvalues input x and y values
		\param iterations number of iterations
		\param outa output value a
		\param outb output value b
	*/
	void calculateExpParameters(vector<pair<double, double> >& xyvalues, int iterations, double& outa, double& outb);


	/**
		\brief Calculate parameters of Gompertz function.
		\param xyvalues input x and y values
		\param outa output value a
		\param outb output value b
		\param outc output value c
	*/
	void calculateGompertzParameters(vector<pair<double, double> >& xyvalues, double& outa, double& outb, double& outc);


	/**
		\brief Calculate parameters of difference of two Gompertz functions.
		\param xyvalues input x and y values
		\param outa1 parameter a1
		\param outb1 parameter b1
		\param outc1 parameter c1
		\param outa2 parameter a2
		\param outb2 parameter b2
		\param outc2 parameter c2
	*/
	void calculateGompertzDiffParameters(vector<pair<double, double> >& xyvalues, double& outa1, double& outb1, double& outc1, double& outa2, double& outb2, double& outc2);


	/**
		\brief Calculate parameters of linear function.
		\param xyvalues input x and y values
		\param iterations number of iterations
		\param outa output value a
		\param outb output value b
	*/
	void calculateLinearParameters(vector<pair<double, double> >& xyvalues, int iterations, double& outa, double& outb);


protected:


	/**
		\brief Handle the mouse wheel event.
		\param event pointer to QWheelEvent
	*/ 
	void wheelEvent(QWheelEvent *event);


	/**
		\brief Handle the mouse move event.
		\param event pointer to QMouseEvent
	*/ 
	void mouseMoveEvent(QMouseEvent *event);


	/**
		\brief Handle the mouse release event.
		\param event pointer to QMouseEvent
	*/ 
	void mouseReleaseEvent(QMouseEvent *event);


	/**
		\brief Handle the mouse press event.
		\param event pointer to QMouseEvent
	*/ 
	void mousePressEvent(QMouseEvent *event);


	/**
		\brief Handle the widget show event.
		\param event pointer to QShowEvent
	*/
	void showEvent(QShowEvent *event);


	/**
		\brief Handle the widget resize event.
		\param event pointer to QResizeEvent
	*/
	void resizeEvent(QResizeEvent *event);


private:

	QWidget* parent;
	QGraphicsScene* scene;
	QMatrix originalmatrix;

	QGraphicsItemGroup* zoomgroup;
	QGraphicsRectItem* zoomrect;
	QGraphicsSimpleTextItem* zoomsimpletextitem;

	QGraphicsSimpleTextItem* cursorsimpletextitem;

	//cPeaksList isotopicpattern;

	int graphtype;
	int graphitemtype;
	int itemsize_0;
	int itemsize_1;
	int itemsize_2;
	//int graphvaluetype;
	int connectiontype;
	int linecolorstate;

	qreal currentscale;
	qreal factor;

	int origwidth;
	int origheight;

	bool calledbyresizeevent;
	deque<int> oldwidth;
	deque<int> oldheight;

	int pressedx;
	int pressedy;

	int currentx;
	int currenty;

	double minxvalue;
	double maxxvalue;

	int topmargin;
	int bottommargin;
	int leftmargin;
	int rightmargin;

	bool firstshow;
	bool enablemousexvalueselection;

	int equationtype;

	double cala;
	double calb;

	vector<double> calibrationxvalues;
	vector<double> calibrationyvalues;

	vector< vector<double> > calibrationmedvectory;

	vector<double> calibrationyvaluesmedian;
	vector<double> calibrationyvaluesmedianq1;
	vector<double> calibrationyvaluesmedianq3;
	vector<double> calibrationyvaluesmedianmin;
	vector<double> calibrationyvaluesmedianmax;

	vector<double> sd;

	vector<QColor> calibrationcolorsvalues;

	vector<double> datax;
	vector<double> datay;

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

	vector<double> dataxsd;
	vector<double> dataysd;
	vector<string> datagroups;

	vector<QColor> datacolorvalues;
	vector<int> datatimevalues;

	vector<int> columnnumbers;

	bool hidelegend;
	bool hidelabels;

	vector<double> parametersa;
	vector<double> parametersb;
	vector<double> parametersc;

	vector<double> parametersa2;
	vector<double> parametersb2;
	vector<double> parametersc2;

	bool parameterdecay;

	map<string, vector<pair<double, double> > > colorgroupswithvaluesaverage;
	map<string, vector<pair<double, double> > > colorgroupswithvaluesmedian;
	vector<QColor> colorgroupsvector;

	string currentselection;


	double getValueFromXPosition(int x, int w);


	int getXPositionFromValue(double value, int w);


	double getValueFromYPosition(int y, int h);


	int getYPositionFromValue(double intensity, int h);


	void redrawScene();


	void updateZoomGroup();


	void calculateMinMaxXValue();


	double getMaximumYValue();


signals:


	/**
		\brief The signal is emitted when the range of x value has been changed.
		\param minxvalue a minimum threshold of x value
		\param maxxvalue a maximum threshold of x value
	*/ 
	void updateXValueInterval(double minxvalue, double maxxvalue);


private slots:


	void zoomIn();


	void zoomOut();


	void normalSize();


	void setXValueInterval(double minxvalue, double maxxvalue);


	void resetXValueInterval();


	//void enableMouseXValueSelectionTool(bool enable);

};

#endif
