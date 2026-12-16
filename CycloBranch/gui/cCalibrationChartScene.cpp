#include "gui/cCalibrationChartScene.h"

//#include <QVBoxLayout>
//#include <QPainter>
#include <QPaintEvent>
#include <QMessageBox>
#include <QPrinter>
#include <QGraphicsSimpleTextItem>
#include <QGraphicsView>
#include <QGraphicsScene>
#include <QScrollBar>
#include <QMatrix>
#include <QGraphicsItemGroup>
#include <QGraphicsRectItem>
#include <QGraphicsSimpleTextItem>
#include <QSvgGenerator>
//#include <QImage>


double calculateR2Value(double a, double b, vector<double> xvalues, vector<double> yvalues) {
	if (xvalues.empty() || yvalues.empty()) {
		return 0;
	}

	double avg = 0;
	for (int i = 0; i < (int)yvalues.size(); i++) {
		avg += yvalues[i];
	}
	avg /= (double)(yvalues.size());

	double sqsumres = 0;
	double sqsumtot = 0;
	double tmpval;

	for (int i = 0; i < (int)yvalues.size(); i++) {
		tmpval = a * xvalues[i] + b;
		tmpval = tmpval - yvalues[i];
		sqsumres += tmpval * tmpval;

		tmpval = yvalues[i] - avg;
		sqsumtot += tmpval * tmpval;
	}

	return 1.0 - sqsumres / sqsumtot;
}


double calculateLOD(double a, vector<double> xvalues, vector<double> yvalues) {
	if ((a == 0) || (xvalues.size() < 3) || (xvalues.size() != yvalues.size())) {
		return 0;
	}

	double slope = a;
	double stddevy = 0;

	int size = (int)xvalues.size();

	double avgx = 0;
	double avgy = 0;
	
	for (int i = 0; i < size; i++) {
		avgx += xvalues[i];
		avgy += yvalues[i];
	}
	avgx /= (double)(size);
	avgy /= (double)(size);

	double part1 = 0;
	double part2 = 0;
	double part3 = 0;
	double xdiff;
	double ydiff;

	for (int i = 0; i < size; i++) {
		xdiff = xvalues[i] - avgx;
		ydiff = yvalues[i] - avgy;
		
		part1 += ydiff * ydiff;
		part2 += xdiff * ydiff;
		part3 += xdiff * xdiff;
	}

	stddevy = sqrt(1.0 / ((double)(size - 2)) * (part1 - part2 * part2 / part3));

	return max(0.0, 3.3 * stddevy / slope);
}


double calculateLOQ(double a, vector<double> xvalues, vector<double> yvalues) {
	return 10.0 / 3.3 * calculateLOD(a, xvalues, yvalues);
}


double computeExpGrowthDecay(double x, double a, double b) {
	return a * pow(econst, b * x);
}


double computeLinear(double x, double a, double b) {
	return a * x + b;
}


double computeGompertz(double x, double a, double b, double c) {
	return a * pow(econst, -b * pow(econst, -c * x));
}


double computeGompertzDiff(double x, double a1, double b1, double c1, double a2, double b2, double c2) {
	return computeGompertz(x, a1, b1, c1) - computeGompertz(x, a2, b2, c2);
}


double computeGompertzError(vector<double>& xvalues, vector<double>& yvalues, double a, double b, double c) {
	if (xvalues.size() != yvalues.size()) {
		return DBL_MAX;
	}

	double err = 0;
	double tmp;
	size_t size = xvalues.size();
	for (size_t i = 0; i < size; i++) {
		tmp = yvalues[i] - computeGompertz(xvalues[i], a, b, c);
		err += tmp * tmp;
	}

	return err;
}


double computeGompertzDiffError(vector<double>& xvalues, vector<double>& yvalues, double a1, double b1, double c1, double a2, double b2, double c2) {
	if (xvalues.size() != yvalues.size()) {
		return DBL_MAX;
	}

	double err = 0;
	double tmp;
	size_t size = xvalues.size();
	for (size_t i = 0; i < size; i++) {
		tmp = yvalues[i] - computeGompertzDiff(xvalues[i], a1, b1, c1, a2, b2, c2);
		err += tmp * tmp;
	}

	return err;
}


double computeGompertzSecondDerivation(double x, double a, double b, double c) {
	return a * b * c * c * pow(econst, -c * x) * ((b * pow(econst, -c * x) - 1) * pow(econst, -b * pow(econst, -c * x)));
}


double computeGompertzSecondDerivationDiff(double x, double a1, double b1, double c1, double a2, double b2, double c2) {
	return computeGompertzSecondDerivation(x, a1, b1, c1) - computeGompertzSecondDerivation(x, a2, b2, c2);
}


cCalibrationChartScene::cCalibrationChartScene(QWidget* parent) {
	this->parent = parent;
	origwidth = 0;
	origheight = 0;
	calledbyresizeevent = false;
	oldwidth.clear();
	oldheight.clear();

	graphtype = 0;
	graphitemtype = 0;
	itemsize_0 = 8;
	itemsize_1 = 16;
	itemsize_2 = 16;
	//graphvaluetype = 0;
	connectiontype = 0;
	linecolorstate = 0;

	currentscale = 1;
	factor = 0.2;
	pressedx = -1;
	pressedy = -1;
	currentx = 0;
	currenty = 0;
	minxvalue = 0;
	maxxvalue = 0;

	topmargin = 0;
	bottommargin = 0;
	leftmargin = 0;
	rightmargin = 0;

	firstshow = true;
	enablemousexvalueselection = true;

	equationtype = 0;

	cala = 1;
	calb = 0;

	calibrationxvalues.clear();
	calibrationyvalues.clear();

	calibrationmedvectory.clear();

	calibrationyvaluesmedian.clear();
	calibrationyvaluesmedianq1.clear();
	calibrationyvaluesmedianq3.clear();
	calibrationyvaluesmedianmin.clear();
	calibrationyvaluesmedianmax.clear();

	sd.clear();

	calibrationcolorsvalues.clear();

	datax.clear();
	datay.clear();

	datamedvectorx.clear();
	datamedvectory.clear();

	dataxmedian.clear();
	dataxmedianq1.clear();
	dataxmedianq3.clear();
	dataxmedianmin.clear();
	dataxmedianmax.clear();

	dataymedian.clear();
	dataymedianq1.clear();
	dataymedianq3.clear();
	dataymedianmin.clear();
	dataymedianmax.clear();

	dataxsd.clear();
	dataysd.clear();
	datagroups.clear();

	datacolorvalues.clear();
	datatimevalues.clear();

	columnnumbers.clear();

	hidelegend = false;
	hidelabels = false;

	parametersa.clear();
	parametersb.clear();
	parametersc.clear();

	parametersa2.clear();
	parametersb2.clear();
	parametersc2.clear();

	parameterdecay = false;

	colorgroupswithvaluesaverage.clear();
	colorgroupswithvaluesmedian.clear();
	colorgroupsvector.clear();

	currentselection.clear();

	scene = new QGraphicsScene(this);

	zoomgroup = new QGraphicsItemGroup();
	zoomrect = new QGraphicsRectItem();
	zoomgroup->addToGroup(zoomrect);
	zoomsimpletextitem = new QGraphicsSimpleTextItem();
	zoomgroup->addToGroup(zoomsimpletextitem);
	scene->addItem(zoomgroup);
	
	cursorsimpletextitem = new QGraphicsSimpleTextItem();
	scene->addItem(cursorsimpletextitem);
}


cCalibrationChartScene::~cCalibrationChartScene() {
	delete scene;
}


void cCalibrationChartScene::initialize() {
	if (graphtype == 0) {
		minxvalue = 0;

		maxxvalue = getMaximumConcentration();
		if (maxxvalue == 0) {
			maxxvalue = 1000;
		}
	}
	else {
		minxvalue = 0;

		maxxvalue = (double)getMaximumCollectionTime();
		if (maxxvalue == 0) {
			maxxvalue = 240;
		}
	}

	emit updateXValueInterval(minxvalue, maxxvalue);

	setScene(scene);

	origwidth = viewport()->width() * 4 / 5;
	origheight = viewport()->height() * 3 / 5;

	// a visualization fix
	origwidth = (origwidth / 10) * 10;
	origheight = (origheight / 10) * 10;

	originalmatrix = matrix();

	calibrationcolorsvalues.clear();

	datax.clear();
	datay.clear();

	datamedvectorx.clear();
	datamedvectory.clear();

	dataxmedian.clear();
	dataxmedianq1.clear();
	dataxmedianq3.clear();
	dataxmedianmin.clear();
	dataxmedianmax.clear();

	dataymedian.clear();
	dataymedianq1.clear();
	dataymedianq3.clear();
	dataymedianmin.clear();
	dataymedianmax.clear();

	dataxsd.clear();
	dataysd.clear();
	datagroups.clear();

	datacolorvalues.clear();
	datatimevalues.clear();

	columnnumbers.clear();

	redrawScene();
}


void cCalibrationChartScene::exportToPDF(QString filename, bool postscript) {
	QPrinter printer;
	if (postscript) {
		printer.setPaperSize(QSizeF(scene->width() + 100, scene->height() + 100), QPrinter::DevicePixel);
		printer.setPageMargins (50, 50, 50, 50, QPrinter::DevicePixel);
	}
	else {
		printer.setPaperSize(QSizeF(scene->width(), scene->height()), QPrinter::DevicePixel);
		printer.setPageMargins (0, 0, 0, 0, QPrinter::DevicePixel);
	}
	printer.setOutputFormat(QPrinter::NativeFormat);
	printer.setOutputFileName(filename);

	QPainter painter;
	if (!painter.begin(&printer)) {
		QMessageBox msgBox;
		QString errstr = "The file cannot be created.";
		#if OS_TYPE == UNX
			errstr += "\nDo you have a properly configured print server (sudo apt-get install cups-pdf) ?";
		#endif
		msgBox.setText(errstr);
		msgBox.exec();
		return;
	}

	painter.setRenderHints(QPainter::Antialiasing|QPainter::TextAntialiasing|QPainter::SmoothPixmapTransform);
	scene->render(&painter);
	painter.end();
}


void cCalibrationChartScene::exportToSVG(QString filename) {
	QSvgGenerator generator;
	generator.setFileName(filename);
	generator.setSize(QSize(scene->width(), scene->height()));
	generator.setViewBox(QRect(0, 0, scene->width(), scene->height()));

	QPainter painter;
	if (!painter.begin(&generator)) {
		QMessageBox msgBox;
		QString errstr = "The file cannot be created.";
		msgBox.setText(errstr);
		msgBox.exec();
		return;
	}

	painter.fillRect(QRect(0, 0, scene->width(), scene->height()), Qt::white);
	scene->render(&painter);
	painter.end();
}


void cCalibrationChartScene::exportToPNG(QString filename) {
	QImage image(scene->width(), scene->height(), QImage::Format_ARGB32);
	image.fill(Qt::white);

	QPainter painter;
	if (!painter.begin(&image)) {
		QMessageBox msgBox;
		QString errstr = "The file cannot be created.";
		msgBox.setText(errstr);
		msgBox.exec();
		return;
	}

	scene->render(&painter);
	painter.end();
	image.save(filename);
}


void cCalibrationChartScene::hideLegend(bool state) {
	hidelegend = state;
	redrawScene();
}


void cCalibrationChartScene::hideLabels(bool state) {
	hidelabels = state;
	redrawScene();
}


void cCalibrationChartScene::setLineParameters(int equationtype, double a, double b, vector<double> xvalues, vector<double> yvalues, vector< vector<double> > medvectory, vector<double> yvaluesmedian, vector<double> yvaluesmedianq1, vector<double> yvaluesmedianq3, vector<double> yvaluesmedianmin, vector<double> yvaluesmedianmax, vector<double> sd) {
	this->equationtype = equationtype;

	this->cala = a;
	this->calb = b;

	this->calibrationxvalues = xvalues;
	this->calibrationyvalues = yvalues;

	this->calibrationmedvectory = medvectory;

	this->calibrationyvaluesmedian = yvaluesmedian;
	this->calibrationyvaluesmedianq1 = calibrationyvaluesmedianq1;
	this->calibrationyvaluesmedianq3 = calibrationyvaluesmedianq3;
	this->calibrationyvaluesmedianmin = calibrationyvaluesmedianmin;
	this->calibrationyvaluesmedianmax = calibrationyvaluesmedianmax;

	this->sd = sd;

	initialize();
}


void cCalibrationChartScene::setData(vector<QColor>& calibrationcolorsvalues, vector<double>& datax, vector<double>& datay, vector< vector<double> >& medvectorx, vector< vector<double> >& medvectory, vector<double>& dataxmedian, vector<double>& dataxmedianq1, vector<double>& dataxmedianq3, vector<double>& dataxmedianmin, vector<double>& dataxmedianmax, vector<double>& dataymedian, vector<double>& dataymedianq1, vector<double>& dataymedianq3, vector<double>& dataymedianmin, vector<double>& dataymedianmax, vector<double>& dataxsd, vector<double>& dataysd, vector<string>& datagroups, vector<QColor>& datacolorvalues, vector<int>& datatimevalues, string& currentselection) {
	this->calibrationcolorsvalues = calibrationcolorsvalues;
	
	this->datax = datax;
	this->datay = datay;

	this->datamedvectorx = medvectorx;
	this->datamedvectory = medvectory;

	this->dataxmedian = dataxmedian;
	this->dataxmedianq1 = dataxmedianq1;
	this->dataxmedianq3 = dataxmedianq3;
	this->dataxmedianmin = dataxmedianmin;
	this->dataxmedianmax = dataxmedianmax;

	this->dataymedian = dataymedian;
	this->dataymedianq1 = dataymedianq1;
	this->dataymedianq3 = dataymedianq3;
	this->dataymedianmin = dataymedianmin;
	this->dataymedianmax = dataymedianmax;

	this->dataxsd = dataxsd;
	this->dataysd = dataysd;
	this->datagroups = datagroups;

	this->datacolorvalues = datacolorvalues;
	this->datatimevalues = datatimevalues;

	this->currentselection = currentselection;

	// for the visualization of metabolic curves
	string colorname;
	colorgroupswithvaluesaverage.clear();
	colorgroupswithvaluesmedian.clear();
	colorgroupsvector.clear();

	bool colorexists;
	if ((datax.size() == datacolorvalues.size()) && (dataxmedian.size() == datacolorvalues.size())) {
		for (int i = 0; i < (int)datax.size(); i++) {
			colorname = datacolorvalues[i].name().toStdString();
			colorgroupswithvaluesaverage[colorname].push_back(make_pair((double)datatimevalues[i], datax[i]));
			colorgroupswithvaluesmedian[colorname].push_back(make_pair((double)datatimevalues[i], dataxmedian[i]));

			colorexists = false;
			for (int j = 0; j < (int)colorgroupsvector.size(); j++) {
				if (datacolorvalues[i] == colorgroupsvector[j]) {
					colorexists = true;
					break;
				}
			}
			if (!colorexists) {
				colorgroupsvector.push_back(datacolorvalues[i]);
			}
		}
	}

	size_t size = datacolorvalues.size();
	columnnumbers.resize(size, -1);
	for (size_t i = 0; i < size; i++) {
		for (size_t j = 0; j < colorgroupsvector.size(); j++) {
			if (datacolorvalues[i] == colorgroupsvector[j]) {
				columnnumbers[i] = (int)j;
			}
		}
	}

	//for (size_t i = 0; i < size; i++) {
	//	cout << i << " " << columnnumbers[i] << endl;
	//}
	//cout << endl;

	if (graphtype == 0) {
		minxvalue = 0;

		maxxvalue = getMaximumConcentration();
		if (maxxvalue == 0) {
			maxxvalue = 1000;
		}
	}
	else {
		minxvalue = 0;

		maxxvalue = (double)getMaximumCollectionTime();
		if (maxxvalue == 0) {
			maxxvalue = 240;
		}
	}

	redrawScene();

	emit updateXValueInterval(minxvalue, maxxvalue);

	if ((connectiontype >= 2) && (connectiontype <= 8)) {
		setConnectionType(connectiontype);
	}
}


void cCalibrationChartScene::setGraphType(int type) {
	graphtype = type;
	redrawScene();
}


void cCalibrationChartScene::setGraphItemType(int type) {
	graphitemtype = type;
	redrawScene();
}

/*
void cCalibrationChartScene::setGraphValueType(int type) {
	graphvaluetype = type;

	// update values if switched between average and median
	setConnectionType(connectiontype);

	redrawScene();
}
*/

void cCalibrationChartScene::setConnectionType(int type) {
	connectiontype = type;

	double outa;
	double outb;
	double outc;

	double outa2;
	double outb2;
	double outc2;

	parametersa.clear();
	parametersb.clear();
	parametersc.clear();

	parametersa2.clear();
	parametersb2.clear();
	parametersc2.clear();

	string name;

	switch (connectiontype) {
		case 0:
			break;
		case 1:
			break;
		case 2:
			parameterdecay = false;
			for (auto& it : colorgroupsvector) {
				name = it.name().toStdString();
				switch (graphitemtype) {
					case 0:
						calculateExpParameters(colorgroupswithvaluesaverage[name], 10, outa, outb);
						break;
					case 1:
						calculateExpParameters(colorgroupswithvaluesaverage[name], 10, outa, outb);
						break;
					case 2:
						calculateExpParameters(colorgroupswithvaluesmedian[name], 10, outa, outb);
						break;
					default:
						break;
				}
				parametersa.push_back(outa);
				parametersb.push_back(outb);
			}
			break;
		case 3:
			parameterdecay = true;
			for (auto& it : colorgroupsvector) {
				name = it.name().toStdString();
				switch (graphitemtype) {
					case 0:
						calculateExpParameters(colorgroupswithvaluesaverage[name], 10, outa, outb);
						break;
					case 1:
						calculateExpParameters(colorgroupswithvaluesaverage[name], 10, outa, outb);
						break;
					case 2:
						calculateExpParameters(colorgroupswithvaluesmedian[name], 10, outa, outb);
						break;
					default:
						break;
				}
				parametersa.push_back(outa);
				parametersb.push_back(outb);
			}
			break;
		case 4:
			parameterdecay = false;
			for (auto& it : colorgroupsvector) {
				name = it.name().toStdString();
				switch (graphitemtype) {
					case 0:
						calculateGompertzParameters(colorgroupswithvaluesaverage[name], outa, outb, outc);
						break;
					case 1:
						calculateGompertzParameters(colorgroupswithvaluesaverage[name], outa, outb, outc);
						break;
					case 2:
						calculateGompertzParameters(colorgroupswithvaluesmedian[name], outa, outb, outc);
						break;
					default:
						break;
				}
				parametersa.push_back(outa);
				parametersb.push_back(outb);
				parametersc.push_back(outc);
			}
			break;
		case 5:
			parameterdecay = true;
			for (auto& it : colorgroupsvector) {
				name = it.name().toStdString();
				switch (graphitemtype) {
					case 0:
						calculateGompertzParameters(colorgroupswithvaluesaverage[name], outa, outb, outc);
						break;
					case 1:
						calculateGompertzParameters(colorgroupswithvaluesaverage[name], outa, outb, outc);
						break;
					case 2:
						calculateGompertzParameters(colorgroupswithvaluesmedian[name], outa, outb, outc);
						break;
					default:
						break;
				}
				parametersa.push_back(outa);
				parametersb.push_back(outb);
				parametersc.push_back(outc);
			}
			break;
		case 6:
			for (auto& it : colorgroupsvector) {
				name = it.name().toStdString();
				switch (graphitemtype) {
					case 0:
						calculateGompertzDiffParameters(colorgroupswithvaluesaverage[name], outa, outb, outc, outa2, outb2, outc2);
						break;
					case 1:
						calculateGompertzDiffParameters(colorgroupswithvaluesaverage[name], outa, outb, outc, outa2, outb2, outc2);
						break;
					case 2:
						calculateGompertzDiffParameters(colorgroupswithvaluesmedian[name], outa, outb, outc, outa2, outb2, outc2);
						break;
					default:
						break;
				}
				parametersa.push_back(outa);
				parametersb.push_back(outb);
				parametersc.push_back(outc);
				parametersa2.push_back(outa2);
				parametersb2.push_back(outb2);
				parametersc2.push_back(outc2);
			}
			break;
		case 7:
			parameterdecay = false;
			for (auto& it : colorgroupsvector) {
				name = it.name().toStdString();
				switch (graphitemtype) {
					case 0:
						calculateLinearParameters(colorgroupswithvaluesaverage[name], 10, outa, outb);
						break;
					case 1:
						calculateLinearParameters(colorgroupswithvaluesaverage[name], 10, outa, outb);
						break;
					case 2:
						calculateLinearParameters(colorgroupswithvaluesmedian[name], 10, outa, outb);
						break;
					default:
						break;
				}
				parametersa.push_back(outa);
				parametersb.push_back(outb);
			}
			break;
		case 8:
			parameterdecay = true;
			for (auto& it : colorgroupsvector) {
				name = it.name().toStdString();
				switch (graphitemtype) {
					case 0:
						calculateLinearParameters(colorgroupswithvaluesaverage[name], 10, outa, outb);
						break;
					case 1:
						calculateLinearParameters(colorgroupswithvaluesaverage[name], 10, outa, outb);
						break;
					case 2:
						calculateLinearParameters(colorgroupswithvaluesmedian[name], 10, outa, outb);
						break;
					default:
						break;
				}
				parametersa.push_back(outa);
				parametersb.push_back(outb);
			}
			break;
		default:
			break;
	}

	redrawScene();
}


void cCalibrationChartScene::setLineColorState(int state) {
	linecolorstate = state;
	redrawScene();
}


void cCalibrationChartScene::setItemSize(int size) {
	switch (graphitemtype) {
		case 0:
			itemsize_0 = size;
			break;
		case 1:
			itemsize_1 = size;
			break;
		case 2:
			itemsize_2 = size;
			break;
		default:
			break;
	}
	redrawScene();
}


int cCalibrationChartScene::getItemSize() {
	switch (graphitemtype) {
		case 0:
			return itemsize_0;
		case 1:
			return itemsize_1;
		case 2:
			return itemsize_2;
		default:
			break;
	}
	return 0;
}


double cCalibrationChartScene::getMaximumConcentration() {
	if ((calibrationxvalues.size() != sd.size()) || (datax.size() != dataxsd.size()) || (dataxmedian.size() != datax.size())) {
		return 0;
	}

	double value = 0;
	double xsd;
	size_t size;

	switch (graphitemtype) {
		case 0:
		case 1:
			size = calibrationxvalues.size();
			for (size_t i = 0; i < size; i++) {
				xsd = 0;
				if (cala != 0) {
					xsd = (sd[i] - calb) / cala;
				}

				if (calibrationxvalues[i] + xsd > value) {
					value = calibrationxvalues[i] + xsd;
				}
			}

			size = datax.size();
			for (size_t i = 0; i < size; i++) {
				if (datax[i] + dataxsd[i] > value) {
					value = datax[i] + dataxsd[i];
				}
			}
			break;
		case 2:
			size = dataxmedianmax.size();
			for (size_t i = 0; i < size; i++) {
				if (dataxmedianmax[i] > value) {
					value = dataxmedianmax[i];
				}
			}
			break;
		default:
			break;
	}
	
	// fixed to see the top of SD line in the graph
	return value * 1.05;
}


int cCalibrationChartScene::getMaximumCollectionTime() {
	int value = 0;
	for (auto it : datatimevalues) {
		if (it > value) {
			value = it;
		}
	}
	return value;
}


void cCalibrationChartScene::calculateExpParameters(vector<pair<double, double> >& xyvalues, int iterations, double& outa, double& outb) {
	if (xyvalues.size() < 2) {
		return;
	}

	vector<double> x;
	vector<double> y;

	for (auto& it : xyvalues) {
		x.push_back(it.first);
		y.push_back(it.second);
	}

	//if (parameterdecay) {
	//	for (auto& it : xyvalues) {
	//		if ((y.size() == 0) || (it.second <= y.back())) {
	//			x.push_back(it.first);
	//			y.push_back(it.second);
	//		}
	//		else {
	//			break;
	//		}
	//	}
	//}
	//else {
	//	for (auto& it : xyvalues) {
	//		if ((y.size() == 0) || (it.second >= y.back())) {
	//			x.push_back(it.first);
	//			y.push_back(it.second);
	//		}
	//		else {
	//			break;
	//		}
	//	}
	//}

	if (y.size() < 2) {
		return;
	}

	long double a, b;

	long double sumy2;
	long double sumxy2;
	long double sumx2y2;

	long double sumy2lny;
	long double sumxy2lny;

	long double y2;
	long double tmp;

	int xsize;

	outa = 0;
	outb = 0;

	double S;
	double oldS = DBL_MAX;
	double olda, oldb;

	for (int i = 0; i < iterations; i++) {

		sumy2 = 0;
		sumxy2 = 0;
		sumx2y2 = 0;

		sumy2lny = 0;
		sumxy2lny = 0;

		y2 = 0;

		xsize = (int)x.size();
		for (int j = 0; j < xsize; j++) {
			if (y[j] <= 0) {
				outa = 0;
				outb = 0;
				return;
			}

			if (i == 0) {
				y2 = y[j] * y[j];
			}
			else {
				y2 = pow(econst, a + b * x[j]);
				y2 *= y2;
			}

			sumy2 += y2;
			sumxy2 += x[j] * y2;
			sumx2y2 += x[j] * x[j] * y2;

			sumy2lny += y2 * log(y[j]);
			sumxy2lny += x[j] * y2 * log(y[j]);
		}

		a = sumxy2 * sumxy2lny - sumy2lny * sumx2y2;
		tmp = sumxy2 * sumxy2 - sumy2 * sumx2y2;
		if (tmp == 0) {
			outa = 0;
			outb = 0;
			return;
		}
		a /= tmp;

		b = sumy2lny - a * sumy2;
		tmp = sumxy2;
		if (tmp == 0) {
			outa = 0;
			outb = 0;
			return;
		}
		b /= tmp;

		//cout << "a: " << a << " b: " << b << endl;

		outa = pow(econst, a);
		outb = b;

		//cout << "A: " << expparametera << " B: " << expparameterb << endl;

		S = 0;
		for (int j = 0; j < xsize; j++) {
			tmp = y[j] - computeExpGrowthDecay(x[j], outa, outb);
			S += tmp * tmp;
		}

		//cout << "iteration: " << i + 1 << ", ";
		//cout << "S: " << S << ", oldS: " << oldS << endl << endl;

		if (i > 0) {
			if (oldS <= S) {
				outa = olda;
				outb = oldb;
				break;
			}
		}

		olda = outa;
		oldb = outb;
		oldS = S;
	}

	if (parameterdecay && (outb >= 0)) {
		outa = 0;
		outb = 0;
	}

	if (!parameterdecay && (outb <= 0)) {
		outa = 0;
		outb = 0;
	}
}


void cCalibrationChartScene::calculateGompertzParameters(vector<pair<double, double> >& xyvalues, double& outa, double& outb, double& outc) {
	if (xyvalues.size() < 2) {
		return;
	}

	vector<double> x;
	vector<double> y;

	double amax = 0;

	for (auto& it : xyvalues) {
		x.push_back(it.first);
		y.push_back(it.second);
		if (it.second > amax) {
			amax = it.second;
		}
	}

	//if (parameterdecay) {
	//	for (auto& it : xyvalues) {
	//		if ((y.size() == 0) || (it.second <= y.back())) {
	//			x.push_back(it.first);
	//			y.push_back(it.second);
	//			if (it.second > amax) {
	//				amax = it.second;
	//			}
	//		}
	//		else {
	//			break;
	//		}
	//	}
	//}
	//else {
	//	for (auto& it : xyvalues) {
	//		if ((y.size() == 0) || (it.second >= y.back())) {
	//			x.push_back(it.first);
	//			y.push_back(it.second);
	//			if (it.second > amax) {
	//				amax = it.second;
	//			}
	//		}
	//		else {
	//			break;
	//		}
	//	}
	//}

	if (y.size() < 2) {
		return;
	}

	double a, b, c, besterr;

	double astart, aend, astep;
	double bstart, bend, bstep;
	double cstart, cend, cstep;

	if (!parameterdecay) {
		if (y[0] / amax <= 0) {
			outa = 0;
			outb = 0;
			outc = 0;
			return;
		}

		a = amax;
		b = -log(y[0] / amax);
		c = 0.1;

		besterr = computeGompertzError(x, y, a, b, c);

		astart = amax;
		aend = 2 * amax;
		astep = 0.01 * amax;

		bstart = x[0];
		bend = x.back();
		bstep = fabs(bend - bstart) / 100.0;

		cstart = 0.01;
		cend = 1.0;
		cstep = 0.01;
	}
	else {
		a = 0;
		b = 0;
		c = 0;

		besterr = DBL_MAX;

		astart = amax;
		aend = 5 * amax;
		astep = 0.01 * aend;

		bstart = 0;
		bend = 1;
		bstep = bend / 100.0;

		cstart = -1;
		cend = -0.01;
		cstep = 0.01;
	}

	if ((astep == 0) || (bstep == 0) || (cstep == 0)) {
		return;
	}

	double currerr;
	for (double aa = astart; aa <= aend; aa += astep) {
		for (double bb = bstart; bb <= bend; bb += bstep) {
			for (double cc = cstart; cc <= cend; cc += cstep) {
				currerr = computeGompertzError(x, y, aa, bb, cc);
				if (currerr < besterr) {
					a = aa;
					b = bb;
					c = cc;

					besterr = currerr;
				}
			}
		}
	}

	//cout << "err: " << besterr << ", a: " << a << ", b: " << b << ", c: " << c << endl;

	outa = a;
	outb = b;
	outc = c;

	if (parameterdecay && (outc >= 0)) {
		outa = 0;
		outb = 0;
		outc = 0;
	}

	if (!parameterdecay && (outc <= 0)) {
		outa = 0;
		outb = 0;
		outc = 0;
	}
}


void cCalibrationChartScene::calculateGompertzDiffParameters(vector<pair<double, double> >& xyvalues, double& outa1, double& outb1, double& outc1, double& outa2, double& outb2, double& outc2) {
	if (xyvalues.size() < 3) {
		return;
	}

	vector<double> x;
	vector<double> y;

	double amax = 0;

	for (auto& it : xyvalues) {
		x.push_back(it.first);
		y.push_back(it.second);
		if (it.second > amax) {
			amax = it.second;
		}
	}

	double a, b1, c1, b2, c2, besterr;

	double astart, aend, astep;
	double bstart1, bend1, bstep1;
	double cstart1, cend1, cstep1;
	double bstart2, bend2, bstep2;
	double cstart2, cend2, cstep2;

	double granularity = 32.0;

	besterr = DBL_MAX;

	astart = amax;
	aend = 2 * amax;
	astep = fabs(aend - astart) / granularity;

	bstart1 = x[0];
	bend1 = x.back();
	bstep1 = fabs(bend1 - bstart1) / granularity;

	cstart1 = 0.01;
	cend1 = 0.5;
	cstep1 = fabs(cend1 - cstart1) / granularity;

	bstart2 = x[0];
	bend2 = x.back();
	bstep2 = fabs(bend2 - bstart2) / granularity;

	cstart2 = 0.01;
	cend2 = 0.5;
	cstep2 = fabs(cend2 - cstart2) / granularity;

	if ((astep == 0) || (bstep1 == 0) || (cstep1 == 0) || (bstep2 == 0) || (cstep2 == 0)) {
		return;
	}

	double currerr;
	for (double aa = aend; aa >= astart; aa -= astep) {
		if (aa / amax < 1.75) {
			break;
		}

		//cout << aa << endl;

		for (double bb1 = bstart1; bb1 <= bend1; bb1 += bstep1) {

			for (double bb2 = bb1; bb2 >= bstart2; bb2 -= bstep2) {

				if (bb1 / bb2 > 2.0) {
					break;
				}

				for (double cc1 = cstart1; cc1 <= cend1; cc1 += cstep1) {		

					for (double cc2 = cc1; cc2 >= cstart2; cc2 -= cstep2) {

						if (cc1 / cc2 > 2.0) {
							break;
						}

						currerr = computeGompertzDiffError(x, y, aa, bb1, cc1, aa, bb2, cc2);
						
						if (currerr < besterr) {
							a = aa;
							b1 = bb1;
							c1 = cc1;
							b2 = bb2;
							c2 = cc2;

							besterr = currerr;

							//cout << "err: " << besterr << ", a: " << a << ", b1: " << b1 << ", c1: " << c1 << ", b2: " << b2 << ", c2: " << c2 << endl;
							//cout << "b1/b2 ratio: " << b1 / b2 << endl;
							//cout << "c1/c2 ratio: " << c1 / c2 << endl;
						}

					}

				}

			}

		}

	}

	outa1 = a;
	outb1 = b1;
	outc1 = c1;
	outa2 = a;
	outb2 = b2;
	outc2 = c2;
}


void cCalibrationChartScene::calculateLinearParameters(vector<pair<double, double> >& xyvalues, int iterations, double& outa, double& outb) {
	if (xyvalues.size() < 2) {
		return;
	}

	vector<double> x;
	vector<double> y;

	for (auto& it : xyvalues) {
		x.push_back(it.first);
		y.push_back(it.second);
	}

	//if (parameterdecay) {
	//	for (auto& it : xyvalues) {
	//		if ((y.size() == 0) || (it.second <= y.back())) {
	//			x.push_back(it.first);
	//			y.push_back(it.second);
	//		}
	//		else {
	//			break;
	//		}
	//	}
	//}
	//else {
	//	for (auto& it : xyvalues) {
	//		if ((y.size() == 0) || (it.second >= y.back())) {
	//			x.push_back(it.first);
	//			y.push_back(it.second);
	//		}
	//		else {
	//			break;
	//		}
	//	}
	//}

	if (y.size() < 2) {
		return;
	}

	outa = 0;
	outb = 0;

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

	int size = (int)x.size();

	for (int i = 0; i < iterations; i++) {

		sumy2 = 0;

		sumx = 0;
		sumx2 = 0;

		sumy = 0;
		sumxy = 0;

		y2 = 0;

		for (int j = 0; j < size; j++) {
			if (i == 0) {
				y2 = y[j] * y[j];
			}
			else {
				y2 = outa * x[j] + outb;
				y2 *= y2;
			}

			sumy2 += y2;

			sumx += x[j] * y2;
			sumx2 += x[j] * x[j] * y2;

			sumy += y[j] * y2;
			sumxy += x[j] * y[j] * y2;
		}

		outa = sumxy * sumy2 - sumy * sumx;
		tmp = sumx2 * sumy2 - sumx * sumx;
		if (tmp == 0) {
			outa = 0;
			outb = 0;
			return;
		}
		outa /= tmp;

		outb = sumy - outa * sumx;
		tmp = sumy2;
		if (tmp == 0) {
			outa = 0;
			outb = 0;
			return;
		}
		outb /= tmp;

		//cout << "iteration: " << i + 1 << ", ";
		//cout << "a: " << outa << ", ";
		//cout << "b: " << outb << endl;

		S = 0;
		for (int j = 0; j < size; j++) {
			tmp = y[j] - (outa * x[j] + outb);
			S += tmp * tmp;
		}

		//cout << "iteration: " << i + 1 << ", ";
		//cout << "S: " << S << ", oldS: " << oldS << endl;
		//cout << endl;

		if (i > 0) {
			if (oldS <= S) {
				outa = olda;
				outb = oldb;
				break;
			}
		}

		olda = outa;
		oldb = outb;
		oldS = S;

	}

	if (parameterdecay && (outa >= 0)) {
		outa = 0;
		outb = 0;
	}

	if (!parameterdecay && (outa <= 0)) {
		outa = 0;
		outb = 0;
	}

	//cout << endl;
}


void cCalibrationChartScene::wheelEvent(QWheelEvent *event) {
	double part, newmin, newmax;

	if (event->delta() > 0) {
		part = fabs(maxxvalue - minxvalue) / 10.0;
		newmin = minxvalue + part;
		newmax = maxxvalue - part;
	}
	else {
		part = fabs(maxxvalue - minxvalue) / 8.0;
		newmin = max(minxvalue - part, 0.0);
		newmax = min(maxxvalue + part, (double)LLONG_MAX /* 1000000.0 */);
	}

	if (newmin < newmax) {
		minxvalue = newmin;
		maxxvalue = newmax;
		emit updateXValueInterval(minxvalue, maxxvalue);
		redrawScene();
		viewport()->update();
	}

	event->accept();
}


void cCalibrationChartScene::mouseMoveEvent(QMouseEvent *event) {
	QGraphicsView::mouseMoveEvent(event);

	QPointF p = mapToScene(event->x(), event->y());

	QPointF curpos;
	curpos.setX(p.x() + 15);
	curpos.setY(p.y() - 2);

	double xval = getValueFromXPosition((int)p.x(), origwidth);
	double yval = getValueFromYPosition((int)p.y(), origheight);
	QString curtext = "x: " + QString::number(xval) + ", y: " + QString::number(yval);

	cursorsimpletextitem->setPos(curpos);
	cursorsimpletextitem->setText(curtext);

	if ((pressedx != -1) && (pressedy != -1)) {
		cursorsimpletextitem->setVisible(false);

		currentx = (int)p.x();
		currenty = (int)p.y();

		if (enablemousexvalueselection) {
			updateZoomGroup();
		}
		else {
			calculateMinMaxXValue();

			emit updateXValueInterval(minxvalue, maxxvalue);

			pressedx = currentx;
			pressedy = currenty;

			redrawScene();
		}
	}
	else {
		if (((int)p.x() >= leftmargin) && ((int)p.x() <= origwidth - rightmargin) && ((int)p.y() >= topmargin) && ((int)p.y() <= origheight - bottommargin)) {
			cursorsimpletextitem->setVisible(true);
		}
		else {
			cursorsimpletextitem->setVisible(false);
		}
	}

	event->accept();
}


void cCalibrationChartScene::mouseReleaseEvent(QMouseEvent *event) {
	QGraphicsView::mouseReleaseEvent(event);

	if (pressedx == currentx) {
		pressedx = -1;
		currentx = -1;

		redrawScene();
	}
    
	if ((event->button() == Qt::LeftButton) && (pressedx != -1) && (pressedy != -1)) {
		calculateMinMaxXValue();

		emit updateXValueInterval(minxvalue, maxxvalue);

		pressedx = -1;
		pressedy = -1;

		redrawScene();
	}

	QPointF p = mapToScene(event->x(), event->y());

	QPointF curpos;
	curpos.setX(p.x() + 15);
	curpos.setY(p.y() - 2);

	double xval = getValueFromXPosition((int)p.x(), origwidth);
	double yval = getValueFromYPosition((int)p.y(), origheight);
	QString curtext = "x: " + QString::number(xval) + ", y: " + QString::number(yval);

	cursorsimpletextitem->setPos(curpos);
	cursorsimpletextitem->setText(curtext);

	if (((int)p.x() >= leftmargin) && ((int)p.x() <= origwidth - rightmargin) && ((int)p.y() >= topmargin) && ((int)p.y() <= origheight - bottommargin)) {
		cursorsimpletextitem->setVisible(true);
	}
	else {
		cursorsimpletextitem->setVisible(false);
	}

	event->accept();
}


void cCalibrationChartScene::mousePressEvent(QMouseEvent *event) {
	QGraphicsView::mousePressEvent(event);

	cursorsimpletextitem->setVisible(false);

	if (event->button() == Qt::LeftButton) {
		QPointF p = mapToScene(event->x(), event->y());
		pressedx = (int)p.x();
		pressedy = (int)p.y();

		currentx = pressedx;
		currenty = pressedy;

		if (enablemousexvalueselection) {
			updateZoomGroup();
		}
	}

	if (event->button() == Qt::RightButton) {
		pressedx = -1;
		pressedy = -1;

		redrawScene();
	}

	//if (enablemousexvalueselection) {
		if (event->button() == Qt::MiddleButton) {
			pressedx = -1;
			pressedy = -1;

			resetXValueInterval();

			redrawScene();
		}
	//}
	
	event->accept();
}


void cCalibrationChartScene::showEvent(QShowEvent *event) {
	QGraphicsView::showEvent(event);

	if (firstshow) {
		normalSize();
		firstshow = false;
	}
}


void cCalibrationChartScene::resizeEvent(QResizeEvent *event) {
	QGraphicsView::resizeEvent(event);
	
	origwidth = viewport()->width() * 4 / 5;
	origheight = viewport()->height() * 3 / 5;

	// a visualization fix
	origwidth = (origwidth / 10) * 10;
	origheight = (origheight / 10) * 10;

	calledbyresizeevent = true;

	redrawScene();	
}


double cCalibrationChartScene::getValueFromXPosition(int x, int w) {
	double value = (double)(x - leftmargin) / (double)(w - leftmargin - rightmargin) * (maxxvalue - minxvalue) + minxvalue;
	return max(0.0, value);
}


int cCalibrationChartScene::getXPositionFromValue(double value, int w) {
	double val = value - minxvalue;
	val /= maxxvalue - minxvalue;
	val *= double(w - leftmargin - rightmargin);
	return (int)val + leftmargin;
}


double cCalibrationChartScene::getValueFromYPosition(int y, int h) {
	double maximumintensity = getMaximumYValue();
	double intensity = (double)(y - topmargin) / (double)(h - topmargin - bottommargin) * maximumintensity;
	intensity = maximumintensity - intensity;
	return max(0.0, intensity);
}


int cCalibrationChartScene::getYPositionFromValue(double intensity, int h) {
	double maximumintensity = getMaximumYValue();
	double val = maximumintensity - intensity;
	val /= maximumintensity;
	val *= double(h - topmargin - bottommargin);
	return max(0, (int)val + topmargin);
}


void cCalibrationChartScene::redrawScene() {
	QGraphicsSimpleTextItem* simpletext;
	QGraphicsTextItem* htmltext;

	QGraphicsLineItem* line;

	int xstep, ystep;
	int w = origwidth;
	int h = origheight;
	int rulergranularity = 10;

	int xmin = getXPositionFromValue(minxvalue, w);
	int xmax = getXPositionFromValue(maxxvalue, w);

	QFont myFont("Arial", 8);
	QFontMetrics fm(myFont);

	int colwidth = itemsize_1;

	if (graphitemtype == 2) {
		colwidth = itemsize_2;
	}

	QList<QGraphicsItem *> usedtextitems;
		
	double maxyvalue = getMaximumYValue();

	scene->removeItem(zoomgroup);
	scene->removeItem(cursorsimpletextitem);

	scene->clear();

	zoomgroup->setVisible(false);
	scene->addItem(zoomgroup);

	cursorsimpletextitem->setVisible(false);
	scene->addItem(cursorsimpletextitem);

	// bug fix - mouseMoveEvent is not fired if any QGraphicsTextItem is not in the scene
	scene->addText("");

	// x axis
	if (graphtype == 0) {
		line = scene->addLine(leftmargin, h - bottommargin, w - rightmargin, h - bottommargin, QPen(Qt::black, 2, Qt::SolidLine));
	}
	else {
		int extension = -1;
		for (auto& it : columnnumbers) {
			if (it > extension) {
				extension = it;
			}
		}
		extension++;
		extension *= colwidth;

		line = scene->addLine(leftmargin, h - bottommargin, w + extension - rightmargin, h - bottommargin, QPen(Qt::black, 2, Qt::SolidLine));
	}
	line->setZValue(1);

	// x axis ruler
	xstep = (w - leftmargin - rightmargin) / rulergranularity;
	for (int i = 0; i < rulergranularity; i++) {
		line = scene->addLine(leftmargin + xstep * i, h - bottommargin, leftmargin + xstep * i, h - bottommargin + 10, QPen(Qt::black, 2, Qt::SolidLine));
		line->setZValue(1);
	}
	line = scene->addLine(w - rightmargin, h - bottommargin, w - rightmargin, h - bottommargin + 10, QPen(Qt::black, 2, Qt::SolidLine));
	line->setZValue(1);

	simpletext = scene->addSimpleText(QString::number(minxvalue), myFont);
	simpletext->setPos(QPointF(leftmargin - simpletext->boundingRect().width() / 2, h - bottommargin + 12));
	simpletext->setZValue(1);

	if (maxxvalue - minxvalue > 0.01) {
		xstep = (w - leftmargin - rightmargin) / rulergranularity;
		for (int i = 1; i < rulergranularity; i++) {
			simpletext = scene->addSimpleText(QString::number(minxvalue + (maxxvalue - minxvalue) / (double)rulergranularity * (double)i), myFont);
			simpletext->setPos(QPointF(leftmargin + xstep * i - simpletext->boundingRect().width() / 2, h - bottommargin + 12));
			simpletext->setZValue(1);
		}
	}

	simpletext = scene->addSimpleText(QString::number(maxxvalue), myFont);
	simpletext->setPos(QPointF(w - rightmargin - simpletext->boundingRect().width() / 2, h - bottommargin + 12));
	simpletext->setZValue(1);


	// y axis
	line = scene->addLine(leftmargin, h - bottommargin, leftmargin, h - bottommargin - std::max(h - topmargin - bottommargin, 0), QPen(Qt::black, 2, Qt::SolidLine));
	line->setZValue(1);

	// y axis ruler
	ystep = (h - topmargin - bottommargin) / rulergranularity;
	for (int i = 0; i < rulergranularity; i++) {
		line = scene->addLine(leftmargin - 10, h - bottommargin - ystep * i, leftmargin, h - bottommargin - ystep * i, QPen(Qt::black, 2, Qt::SolidLine));
		line->setZValue(1);
	}
	line = scene->addLine(leftmargin - 10, h - bottommargin - std::max(h - topmargin - bottommargin, 0), leftmargin, h - bottommargin - std::max(h - topmargin - bottommargin, 0), QPen(Qt::black, 2, Qt::SolidLine));
	line->setZValue(1);

	simpletext = scene->addSimpleText(QString::number(0), myFont);
	simpletext->setPos(QPointF(leftmargin - 15 - simpletext->boundingRect().width(), h - bottommargin - simpletext->boundingRect().height() / 2));
	simpletext->setZValue(1);

	ystep = (h - topmargin - bottommargin) / rulergranularity;
	if (maxyvalue > 0) {
		for (int i = 1; i < rulergranularity; i++) {
			simpletext = scene->addSimpleText(QString::number(maxyvalue / (double)rulergranularity * (double)i), myFont);
			simpletext->setPos(QPointF(leftmargin - 15 - simpletext->boundingRect().width(), h - bottommargin - simpletext->boundingRect().height() / 2 - ystep * i));
			simpletext->setZValue(1);
		}
	}

	if (maxyvalue > 0) {
		simpletext = scene->addSimpleText(QString::number(maxyvalue), myFont);
		simpletext->setPos(QPointF(leftmargin - 15 - simpletext->boundingRect().width(), h - bottommargin - std::max(h - topmargin - bottommargin, 0) - simpletext->boundingRect().height() / 2));
		simpletext->setZValue(1);
	}

	if (graphtype == 1) {

		if (!hidelegend) {
			simpletext = scene->addSimpleText(currentselection.c_str(), myFont);
			simpletext->setPos(QPointF(leftmargin, topmargin - 40 - simpletext->boundingRect().height()));
			simpletext->setZValue(1);
		}

		if ((connectiontype >= 2) && (connectiontype <= 8)) {
			if ((parametersa.size() == colorgroupsvector.size()) && (parametersb.size() == colorgroupsvector.size())) {
				for (int i = 0; i < (int)colorgroupsvector.size(); i++) {
					QString qstr;

					if ((connectiontype == 2) || (connectiontype == 3)) {
						qstr = "y = ";
						qstr += QString::number(parametersa[i], 'g', 6);
						qstr += " e^( ";
						qstr += QString::number(parametersb[i], 'g', 6);
						qstr += "x )";
					}

					if ((connectiontype == 4) || (connectiontype == 5)) {
						qstr = "y = ";
						qstr += QString::number(parametersa[i], 'g', 6);
						qstr += " e^( ";
						qstr += QString::number(-parametersb[i], 'g', 6);
						qstr += " e^( ";
						qstr += QString::number(-parametersc[i], 'g', 6);
						qstr += "x ) )";

						if (((connectiontype == 4) && ((parametersb[i] >= 1) && (parametersc[i] >= 0))) || ((connectiontype == 5) && ((parametersb[i] > 0) && (parametersc[i] < 0)))) {
							double inflectionx = log(parametersb[i]) / parametersc[i];
							double inflectiony = computeGompertz(inflectionx, parametersa[i], parametersb[i], parametersc[i]);
							double maxgrowthrate = parametersa[i] * parametersc[i] / econst;

							qstr += ", inflection point: [";
							qstr += QString::number(inflectionx, 'g', 6);
							qstr += ", ";
							qstr += QString::number(inflectiony, 'g', 6);
							qstr += "]";
							if (connectiontype == 4) {
								qstr += ", max. growth rate: ";
							}
							else {
								qstr += ", max. decay rate: ";
							}
							qstr += QString::number(fabs(maxgrowthrate), 'g', 6);
							// to do - print units [ y axis units / x axis units ]

							double inflxval, inflyval;

							if (graphitemtype == 0) {
								inflxval = getXPositionFromValue(inflectionx, w);
								inflyval = getYPositionFromValue(inflectiony, h);
							}
							else {
								inflxval = getXPositionFromValue(inflectionx, w) + colwidth * columnnumbers[i] + colwidth / 2;
								inflyval = getYPositionFromValue(inflectiony, h);
							}

							if (linecolorstate == 0) {
								scene->addLine(inflxval - 5, inflyval, inflxval + 5, inflyval, QPen(Qt::gray, 2, Qt::SolidLine));
								scene->addLine(inflxval, inflyval - 5, inflxval, inflyval + 5, QPen(Qt::gray, 2, Qt::SolidLine));
							}
							else {
								scene->addLine(inflxval - 5, inflyval, inflxval + 5, inflyval, QPen(colorgroupsvector[i], 2, Qt::SolidLine));
								scene->addLine(inflxval, inflyval - 5, inflxval, inflyval + 5, QPen(colorgroupsvector[i], 2, Qt::SolidLine));
							}
						}
					}

					if (connectiontype == 6) {
						vector<double> inflection;
						double der, derprev;
						int step = 1;

						derprev = computeGompertzSecondDerivationDiff(getValueFromXPosition(xmin, w), parametersa[i], parametersb[i], parametersc[i], parametersa2[i], parametersb2[i], parametersc2[i]);
						for (int j = xmin + 1; j < xmax; j += step) {
							der = computeGompertzSecondDerivationDiff(getValueFromXPosition(j, w), parametersa[i], parametersb[i], parametersc[i], parametersa2[i], parametersb2[i], parametersc2[i]);
							if (derprev * der < 0) {
								inflection.push_back(getValueFromXPosition(j, w));
							}
							derprev = der;
						}

						qstr = "y = ";
						qstr += QString::number(parametersa[i], 'g', 6);
						qstr += " e^( ";
						qstr += QString::number(-parametersb[i], 'g', 6);
						qstr += " e^( ";
						qstr += QString::number(-parametersc[i], 'g', 6);
						qstr += "x ) )";
						qstr += " - ";
						qstr += QString::number(parametersa2[i], 'g', 6);
						qstr += " e^( ";
						qstr += QString::number(-parametersb2[i], 'g', 6);
						qstr += " e^( ";
						qstr += QString::number(-parametersc2[i], 'g', 6);
						qstr += "x ) )";

						qstr += ", inflection points: ";

						double inflxval, inflyval;
						bool infladded = false;

						for (size_t j = 0; j < inflection.size(); j++) {
							if (graphitemtype == 0) {
								inflxval = getXPositionFromValue(inflection[j], w);
								inflyval = getYPositionFromValue(computeGompertzDiff(inflection[j], parametersa[i], parametersb[i], parametersc[i], parametersa2[i], parametersb2[i], parametersc2[i]), h);
							}
							else {
								inflxval = getXPositionFromValue(inflection[j], w) + colwidth * columnnumbers[i] + colwidth / 2;
								inflyval = getYPositionFromValue(computeGompertzDiff(inflection[j], parametersa[i], parametersb[i], parametersc[i], parametersa2[i], parametersb2[i], parametersc2[i]), h);
							}

							if (inflyval < h) {
								if (linecolorstate == 0) {
									scene->addLine(inflxval - 5, inflyval, inflxval + 5, inflyval, QPen(Qt::gray, 2, Qt::SolidLine));
									scene->addLine(inflxval, inflyval - 5, inflxval, inflyval + 5, QPen(Qt::gray, 2, Qt::SolidLine));
								}
								else {
									scene->addLine(inflxval - 5, inflyval, inflxval + 5, inflyval, QPen(colorgroupsvector[i], 2, Qt::SolidLine));
									scene->addLine(inflxval, inflyval - 5, inflxval, inflyval + 5, QPen(colorgroupsvector[i], 2, Qt::SolidLine));
								}

								if (infladded) {
									qstr += ", ";
								}
								qstr += "[";
								qstr += QString::number(inflection[j], 'g', 6);
								qstr += ", ";
								qstr += QString::number(computeGompertzDiff(inflection[j], parametersa[i], parametersb[i], parametersc[i], parametersa2[i], parametersb2[i], parametersc2[i]), 'f', 6);
								qstr += "]";

								infladded = true;
							}
						}
					}

					if ((connectiontype == 7) || (connectiontype == 8)) {
						qstr = "y = ";
						qstr += QString::number(parametersa[i], 'g', 6);
						qstr += "x ";
						if (parametersb[i] >= 0) {
							qstr += "+ ";
						}
						else {
							qstr += "- ";
						}
						qstr += QString::number(fabs(parametersb[i]), 'g', 6);
					}

					if (!hidelegend) {
						if (graphitemtype == 0) {
							scene->addEllipse(QRectF(leftmargin, h - bottommargin + 40 + i * 2 * itemsize_0, itemsize_0, itemsize_0), QPen(colorgroupsvector[i], 1, Qt::SolidLine), QBrush(colorgroupsvector[i]));

							simpletext = scene->addSimpleText(qstr, myFont);
							simpletext->setPos(QPointF(leftmargin + 50, h - bottommargin + 40 + i * 2 * itemsize_0));
							simpletext->setZValue(1);
						}
						else {
							scene->addRect(QRectF(leftmargin, h - bottommargin + 40 + i * 2 * itemsize_1, itemsize_1, itemsize_1), QPen(colorgroupsvector[i], 1, Qt::SolidLine), QBrush(colorgroupsvector[i]));

							simpletext = scene->addSimpleText(qstr, myFont);
							simpletext->setPos(QPointF(leftmargin + 50, h - bottommargin + 40 + i * 2 * itemsize_1));
							simpletext->setZValue(1);
						}
					}
				}
			}
		}
	}

	string graphlabel;

	// calibration curve
	if (graphtype == 0) {

		QPainterPath rpath;
		const int rpathstep = 1;

		int xval, yval, tmpyval1, tmpyval2;

		for (int i = xmin; i < xmax; i += rpathstep) {
			yval = getYPositionFromValue(cala * getValueFromXPosition(i, w) + calb, h);

			if (rpath.elementCount() == 0) {
				if (yval <= h - bottommargin) {
					rpath.moveTo(i, yval);
				}
			}
			else {
				if (yval >= topmargin) {
					rpath.lineTo(i, yval);
				}
			}
		}

		scene->addPath(rpath, QPen(Qt::gray, 2, Qt::SolidLine));

		if (calibrationxvalues.size() == calibrationcolorsvalues.size()) {
			for (int i = 0; i < (int)calibrationxvalues.size(); i++) {
				xval = getXPositionFromValue(calibrationxvalues[i], w);

				//switch (graphitemtype) {
				//	case 0:
				//		yval = getYPositionFromValue(calibrationyvalues[i], h);
				//		break;
				//	case 1:
				//		yval = getYPositionFromValue(calibrationyvalues[i], h);
				//		break;
				//	case 2:
				//		yval = getYPositionFromValue(calibrationyvaluesmedian[i], h);
				//		break;
				//	default:
				//		break;
				//}

				yval = getYPositionFromValue(calibrationyvalues[i], h);

				if ((xval >= xmin) && (xval <= xmax) && (yval >= topmargin) && (yval <= h - bottommargin)) {
					tmpyval1 = getYPositionFromValue(min(maxyvalue, calibrationyvalues[i] + sd[i]), h);
					tmpyval2 = max(topmargin, tmpyval1);
					scene->addLine(xval, yval, xval, tmpyval2, QPen(Qt::black, 1, Qt::DashLine));

					if (tmpyval1 > topmargin) {
						scene->addLine(xval - 5, tmpyval2, xval + 5, tmpyval2, QPen(Qt::black, 2, Qt::SolidLine));
					}

					tmpyval1 = getYPositionFromValue(min(maxyvalue, calibrationyvalues[i] - sd[i]), h);
					tmpyval2 = min(h - bottommargin, tmpyval1);
					scene->addLine(xval, yval, xval, tmpyval2, QPen(Qt::black, 1, Qt::DashLine));

					if (tmpyval1 < h - bottommargin) {
						scene->addLine(xval - 5, tmpyval2, xval + 5, tmpyval2, QPen(Qt::black, 2, Qt::SolidLine));
					}

					scene->addEllipse(QRectF(xval - itemsize_0 / 2, yval - itemsize_0 / 2, itemsize_0, itemsize_0), QPen(calibrationcolorsvalues[i], 1, Qt::SolidLine), QBrush(calibrationcolorsvalues[i]));
				}
			}
		}

		if ((datax.size() == datacolorvalues.size()) && (datamedvectorx.size() == datax.size()) && (dataxmedian.size() == datax.size()) && (dataxmedianq1.size() == datax.size()) && (dataxmedianq3.size() == datax.size()) && (dataxmedianmin.size() == datax.size()) && (dataxmedianmax.size() == datax.size())) {
			for (int i = 0; i < (int)datax.size(); i++) {

				//switch (graphitemtype) {
				//	case 0:
				//		xval = getXPositionFromValue(datax[i], w);
				//		yval = getYPositionFromValue(datay[i], h);
				//		break;
				//	case 1:
				//		xval = getXPositionFromValue(datax[i], w);
				//		yval = getYPositionFromValue(datay[i], h);
				//		break;
				//	case 2:
				//		xval = getXPositionFromValue(dataxmedian[i], w);
				//		yval = getYPositionFromValue(dataymedian[i], h);
				//		break;
				//	default:
				//		break;
				//}

				xval = getXPositionFromValue(datax[i], w);
				yval = getYPositionFromValue(datay[i], h);

				if ((xval >= xmin) && (xval <= xmax) && (yval >= topmargin) && (yval <= h - bottommargin)) {
					tmpyval1 = getYPositionFromValue(min(maxyvalue, datay[i] + dataysd[i]), h);
					tmpyval2 = max(topmargin, tmpyval1);
					scene->addLine(xval, yval, xval, tmpyval2, QPen(Qt::black, 1, Qt::DashLine));

					if (tmpyval1 > topmargin) {
						scene->addLine(xval - 5, tmpyval2, xval + 5, tmpyval2, QPen(Qt::black, 2, Qt::SolidLine));
					}

					tmpyval1 = getYPositionFromValue(min(maxyvalue, datay[i] - dataysd[i]), h);
					tmpyval2 = min(h - bottommargin, tmpyval1);
					scene->addLine(xval, yval, xval, tmpyval2, QPen(Qt::black, 1, Qt::DashLine));

					if (tmpyval1 < h - bottommargin) {
						scene->addLine(xval - 5, tmpyval2, xval + 5, tmpyval2, QPen(Qt::black, 2, Qt::SolidLine));
					}

					scene->addEllipse(QRectF(xval - itemsize_0 / 2, yval - itemsize_0 / 2, itemsize_0, itemsize_0), QPen(datacolorvalues[i], 1, Qt::SolidLine), QBrush(datacolorvalues[i]));
				}
			}
		}

		if (!hidelabels) {
			graphlabel = "y = " + to_string(cala) + "x";
			if (calb != 0) {
				if (calb > 0) {
					graphlabel += " + " + to_string(calb);
				}
				else {
					graphlabel += " - " + to_string(fabs(calb));
				}
			}
		}

		htmltext = scene->addText("", myFont);
		htmltext->setHtml(graphlabel.c_str());
		htmltext->setPos(QPointF(leftmargin + 10, topmargin));
		htmltext->setZValue(1);

		int linespace = 16;

		if (!calibrationxvalues.empty() && (equationtype < 2)) {
			if (!hidelabels) {
				graphlabel = "R<sup>2</sup> = " + to_string(calculateR2Value(cala, calb, calibrationxvalues, calibrationyvalues));

				htmltext = scene->addText("", myFont);
				htmltext->setHtml(graphlabel.c_str());
				htmltext->setPos(QPointF(leftmargin + 10, topmargin + linespace));
				htmltext->setZValue(1);

				graphlabel = "LOD = " + to_string(calculateLOD(cala, calibrationxvalues, calibrationyvalues));

				htmltext = scene->addText("", myFont);
				htmltext->setHtml(graphlabel.c_str());
				htmltext->setPos(QPointF(leftmargin + 10, topmargin + 3 * linespace));
				htmltext->setZValue(1);

				graphlabel = "LOQ = " + to_string(calculateLOQ(cala, calibrationxvalues, calibrationyvalues));

				htmltext = scene->addText("", myFont);
				htmltext->setHtml(graphlabel.c_str());
				htmltext->setPos(QPointF(leftmargin + 10, topmargin + 4 * linespace));
				htmltext->setZValue(1);
			}
		}

		if (!hidelabels) {

			usedtextitems.clear();

			for (int i = (int)calibrationxvalues.size() - 1; i >= 0; i--) {
				xval = getXPositionFromValue(calibrationxvalues[i], w);

				//switch (graphitemtype) {
				//	case 0:
				//		yval = getYPositionFromValue(calibrationyvalues[i], h);
				//		break;
				//	case 1:
				//		yval = getYPositionFromValue(calibrationyvalues[i], h);
				//		break;
				//	case 2:
				//		yval = getYPositionFromValue(calibrationyvaluesmedian[i], h);
				//		break;
				//	default:
				//		break;
				//}

				yval = getYPositionFromValue(calibrationyvalues[i], h);

				if ((xval >= xmin) && (xval <= xmax) && (yval >= topmargin) && (yval <= h - bottommargin)) {
					graphlabel = "Calib. " + to_string(calibrationxvalues[i]);
					simpletext = scene->addSimpleText(graphlabel.c_str(), myFont);
					simpletext->setPos(QPointF(xval + 10, yval - 5));
					simpletext->setZValue(1);

					for (auto& it : usedtextitems) {
						if (simpletext->collidesWithItem(it, Qt::IntersectsItemBoundingRect)) {
							scene->removeItem(simpletext);
							simpletext = 0;
							break;
						}
					}

					if (simpletext) {
						usedtextitems.append(simpletext);
					}
				}
			}

			for (int i = (int)datax.size() - 1; i >= 0; i--) {

				//switch (graphitemtype) {
				//	case 0:
				//		xval = getXPositionFromValue(datax[i], w);
				//		yval = getYPositionFromValue(datay[i], h);
				//		break;
				//	case 1:
				//		xval = getXPositionFromValue(datax[i], w);
				//		yval = getYPositionFromValue(datay[i], h);
				//		break;
				//	case 2:
				//		xval = getXPositionFromValue(dataxmedian[i], w);
				//		yval = getYPositionFromValue(dataymedian[i], h);
				//		break;
				//	default:
				//		break;
				//}

				xval = getXPositionFromValue(datax[i], w);
				yval = getYPositionFromValue(datay[i], h);

				if ((xval >= xmin) && (xval <= xmax) && (yval >= topmargin) && (yval <= h - bottommargin)) {
					graphlabel = datagroups[i];
					simpletext = scene->addSimpleText(graphlabel.c_str(), myFont);
					simpletext->setPos(QPointF(xval + 10, yval - 5));
					simpletext->setZValue(1);

					for (auto& it : usedtextitems) {
						if (simpletext->collidesWithItem(it, Qt::IntersectsItemBoundingRect)) {
							scene->removeItem(simpletext);
							simpletext = 0;
							break;
						}
					}

					if (simpletext) {
						usedtextitems.append(simpletext);
					}
				}
			}

		}

	}
	// metabolic curve
	else {

		int xval, yval, tmpyval1, tmpyval2;

		map<string, vector<pair<int, int> > > colorgroupswithpositions;
		map<string, int> colorgroupsxoffsets;

		const int step = 1;
		int offset;

		if ((datax.size() == datacolorvalues.size()) && (datamedvectorx.size() == datax.size()) && (dataxmedian.size() == datax.size()) && (dataxmedianq1.size() == datax.size()) && (dataxmedianq3.size() == datax.size()) && (dataxmedianmin.size() == datax.size()) && (dataxmedianmax.size() == datax.size())) {
			for (int i = 0; i < (int)datax.size(); i++) {

				switch (graphitemtype) {
					case 0:
						xval = getXPositionFromValue(datatimevalues[i], w);
						yval = getYPositionFromValue(datax[i], h);
						break;
					case 1:
						xval = getXPositionFromValue(datatimevalues[i], w);
						yval = getYPositionFromValue(datax[i], h);
						break;
					case 2:
						xval = getXPositionFromValue(datatimevalues[i], w);
						yval = getYPositionFromValue(dataxmedian[i], h);
						break;
					default:
						break;
				}

				string colorname = datacolorvalues[i].name().toStdString();
				if (colorgroupsxoffsets.count(colorname) == 0) {
					colorgroupsxoffsets[colorname] = colwidth * columnnumbers[i] + colwidth / 2;
				}

				if ((xval >= xmin) && (xval <= xmax) && (yval >= topmargin) && (yval <= h - bottommargin)) {

					colorgroupswithpositions[colorname].push_back(make_pair(xval, yval));

					int yvalmedq1, yvalmedq3;
					int tempy;

					switch (graphitemtype) {
						case 0:
							tmpyval1 = getYPositionFromValue(min(maxyvalue, datax[i] + dataxsd[i]), h);
							tmpyval2 = max(topmargin, tmpyval1);
							scene->addLine(xval, yval, xval, tmpyval2, QPen(Qt::black, 1, Qt::DashLine));

							if (tmpyval1 > topmargin) {
								scene->addLine(xval - 5, tmpyval2, xval + 5, tmpyval2, QPen(Qt::black, 2, Qt::SolidLine));
							}

							tmpyval1 = getYPositionFromValue(min(maxyvalue, datax[i] - dataxsd[i]), h);
							tmpyval2 = min(h - bottommargin, tmpyval1);
							scene->addLine(xval, yval, xval, tmpyval2, QPen(Qt::black, 1, Qt::DashLine));

							if (tmpyval1 < h - bottommargin) {
								scene->addLine(xval - 5, tmpyval2, xval + 5, tmpyval2, QPen(Qt::black, 2, Qt::SolidLine));
							}

							scene->addEllipse(QRectF(xval - itemsize_0 / 2, yval - itemsize_0 / 2, itemsize_0, itemsize_0), QPen(datacolorvalues[i], 1, Qt::SolidLine), QBrush(datacolorvalues[i]));
							break;
						case 1:
							scene->addRect(QRectF(xval + colwidth * columnnumbers[i], yval, colwidth, h - bottommargin - yval), QPen(datacolorvalues[i], 1, Qt::SolidLine), QBrush(datacolorvalues[i]));

							tmpyval1 = getYPositionFromValue(min(maxyvalue, datax[i] + dataxsd[i]), h);
							tmpyval2 = max(topmargin, tmpyval1);
							scene->addLine(xval + colwidth * columnnumbers[i] + colwidth / 2, yval, xval + colwidth * columnnumbers[i] + colwidth / 2, tmpyval2, QPen(Qt::black, 1, Qt::DashLine));

							if (tmpyval1 > topmargin) {
								scene->addLine(xval - 5 + colwidth * columnnumbers[i] + colwidth / 2, tmpyval2, xval + 5 + colwidth * columnnumbers[i] + colwidth / 2, tmpyval2, QPen(Qt::black, 2, Qt::SolidLine));
							}

							tmpyval1 = getYPositionFromValue(min(maxyvalue, datax[i] - dataxsd[i]), h);
							tmpyval2 = min(h - bottommargin, tmpyval1);
							scene->addLine(xval + colwidth * columnnumbers[i] + colwidth / 2, yval, xval + colwidth * columnnumbers[i] + colwidth / 2, tmpyval2, QPen(Qt::black, 1, Qt::DashLine));

							if (tmpyval1 < h - bottommargin) {
								scene->addLine(xval - 5 + colwidth * columnnumbers[i] + colwidth / 2, tmpyval2, xval + 5 + colwidth * columnnumbers[i] + colwidth / 2, tmpyval2, QPen(Qt::black, 2, Qt::SolidLine));
							}
							break;
						case 2:
							yvalmedq1 = getYPositionFromValue(dataxmedianq1[i], h);
							yvalmedq3 = getYPositionFromValue(dataxmedianq3[i], h);

							tmpyval1 = getYPositionFromValue(min(maxyvalue, dataxmedianmax[i]), h);
							tmpyval2 = max(topmargin, tmpyval1);

							// box
							scene->addRect(QRectF(xval + colwidth * columnnumbers[i], yvalmedq3, colwidth, yvalmedq1 - yvalmedq3), QPen(datacolorvalues[i], 1, Qt::SolidLine), QBrush(datacolorvalues[i]));

							// line between top and q3
							scene->addLine(xval + colwidth * columnnumbers[i] + colwidth / 2, yvalmedq3, xval + colwidth * columnnumbers[i] + colwidth / 2, tmpyval2, QPen(Qt::black, 1, Qt::DashLine));

							if (tmpyval1 > topmargin) {
								// top line
								scene->addLine(xval - 5 + colwidth * columnnumbers[i] + colwidth / 2, tmpyval2, xval + 5 + colwidth * columnnumbers[i] + colwidth / 2, tmpyval2, QPen(Qt::black, 2, Qt::SolidLine));
							}

							tmpyval1 = getYPositionFromValue(min(maxyvalue, dataxmedianmin[i]), h);
							tmpyval2 = min(h - bottommargin, tmpyval1);

							// line between bottom and q1
							scene->addLine(xval + colwidth * columnnumbers[i] + colwidth / 2, yvalmedq1, xval + colwidth * columnnumbers[i] + colwidth / 2, tmpyval2, QPen(Qt::black, 1, Qt::DashLine));

							if (tmpyval1 < h - bottommargin) {
								// bottom line
								scene->addLine(xval - 5 + colwidth * columnnumbers[i] + colwidth / 2, tmpyval2, xval + 5 + colwidth * columnnumbers[i] + colwidth / 2, tmpyval2, QPen(Qt::black, 2, Qt::SolidLine));
							}

							tmpyval1 = getYPositionFromValue(min(maxyvalue, dataxmedianq3[i]), h);
							tmpyval2 = max(topmargin, tmpyval1);
							
							// box - left and right upper part
							scene->addLine(xval - colwidth / 2 + colwidth * columnnumbers[i] + colwidth / 2, yval, xval - colwidth / 2 + colwidth * columnnumbers[i] + colwidth / 2, tmpyval2, QPen(Qt::black, 1, Qt::SolidLine));
							scene->addLine(xval + colwidth / 2 + colwidth * columnnumbers[i] + colwidth / 2, yval, xval + colwidth / 2 + colwidth * columnnumbers[i] + colwidth / 2, tmpyval2, QPen(Qt::black, 1, Qt::SolidLine));

							//if (tmpyval1 > topmargin) {
								// box top
								scene->addLine(xval - colwidth / 2 + colwidth * columnnumbers[i] + colwidth / 2, tmpyval2, xval + colwidth / 2 + colwidth * columnnumbers[i] + colwidth / 2, tmpyval2, QPen(Qt::black, 1, Qt::SolidLine));
							//}

							tmpyval1 = getYPositionFromValue(min(maxyvalue, dataxmedianq1[i]), h);
							tmpyval2 = min(h - bottommargin, tmpyval1);

							// box - left and right bottom part
							scene->addLine(xval - colwidth / 2 + colwidth * columnnumbers[i] + colwidth / 2, yval, xval - colwidth / 2 + colwidth * columnnumbers[i] + colwidth / 2, tmpyval2, QPen(Qt::black, 1, Qt::SolidLine));
							scene->addLine(xval + colwidth / 2 + colwidth * columnnumbers[i] + colwidth / 2, yval, xval + colwidth / 2 + colwidth * columnnumbers[i] + colwidth / 2, tmpyval2, QPen(Qt::black, 1, Qt::SolidLine));

							//if (tmpyval1 < h - bottommargin) {
								// box bottom
								scene->addLine(xval - colwidth / 2 + colwidth * columnnumbers[i] + colwidth / 2, tmpyval2, xval + colwidth / 2 + colwidth * columnnumbers[i] + colwidth / 2, tmpyval2, QPen(Qt::black, 1, Qt::SolidLine));
							//}

							tmpyval1 = getYPositionFromValue(min(maxyvalue, dataxmedian[i]), h);

							// median
							scene->addLine(xval - colwidth / 2 + colwidth * columnnumbers[i] + colwidth / 2, tmpyval1, xval + colwidth / 2 + colwidth * columnnumbers[i] + colwidth / 2, tmpyval1, QPen(Qt::black, 2, Qt::SolidLine));

							// individual points
							for (size_t j = 0; j < datamedvectorx[i].size(); j++) {
								tempy = getYPositionFromValue(datamedvectorx[i][j], h);
								//scene->addLine(xval + colwidth * columnnumbers[i] + colwidth / 2 - 5, tempy + 5, xval + colwidth * columnnumbers[i] + colwidth / 2 + 5, tempy - 5, QPen(Qt::black, 1, Qt::SolidLine));
								//scene->addLine(xval + colwidth * columnnumbers[i] + colwidth / 2 - 5, tempy - 5, xval + colwidth * columnnumbers[i] + colwidth / 2 + 5, tempy + 5, QPen(Qt::black, 1, Qt::SolidLine));

								scene->addEllipse(QRectF(xval + colwidth * columnnumbers[i] + colwidth / 2 - 3, tempy - 3, 6, 6), QPen(Qt::black, 1, Qt::SolidLine));
							}
							break;
						default:
							break;
					}
				}
			}

			if (graphitemtype == 0) {
				switch (connectiontype) {
					case 0:
						break;
					case 1:
						for (auto& it : colorgroupswithpositions) {
							QPainterPath rpath;
							QColor linecolor;
							linecolor.setNamedColor(it.first.c_str());

							vector<pair<int, int> > rpathvector = it.second;
							if (rpathvector.size() > 1) {
								sort(rpathvector.begin(), rpathvector.end());

								for (int i = 0; i < (int)rpathvector.size(); i++) {
									if (i == 0) {
										rpath.moveTo(rpathvector[i].first, rpathvector[i].second);
									}
									else {
										rpath.lineTo(rpathvector[i].first, rpathvector[i].second);
									}
								}
								QGraphicsPathItem* pathitem;
								if (linecolorstate == 0) {
									pathitem = scene->addPath(rpath, QPen(Qt::gray, 1, Qt::SolidLine));
									pathitem->setZValue(-1);
								}
								else {
									pathitem = scene->addPath(rpath, QPen(linecolor, 1, Qt::SolidLine));
									pathitem->setZValue(-1);
								}
							}
						}
						break;
					case 2:
					case 3:
						if (parametersa.size() == colorgroupsvector.size()) {
							for (size_t k = 0; k < parametersa.size(); k++) {
								QPainterPath rpath;
								for (int i = xmin; i < xmax; i += step) {
									int ypos = getYPositionFromValue(computeExpGrowthDecay(getValueFromXPosition(i, w), parametersa[k], parametersb[k]), h);

									if ((ypos > 0) && (ypos < h - bottommargin)) {
										if (rpath.elementCount() == 0) {
											rpath.moveTo(i, ypos);
										}
										else {
											rpath.lineTo(i, ypos);
										}
									}
								}
								QGraphicsPathItem* pathitem;
								if (linecolorstate == 0) {
									pathitem = scene->addPath(rpath, QPen(Qt::gray, 1, Qt::SolidLine));
									pathitem->setZValue(-1);
								}
								else {
									pathitem = scene->addPath(rpath, QPen(colorgroupsvector[k], 1, Qt::SolidLine));
									pathitem->setZValue(-1);
								}
							}
						}
						break;
					case 4:
					case 5:
						if (parametersa.size() == colorgroupsvector.size()) {
							for (size_t k = 0; k < parametersa.size(); k++) {
								QPainterPath rpath;
								for (int i = xmin; i < xmax; i += step) {
									int ypos = getYPositionFromValue(computeGompertz(getValueFromXPosition(i, w), parametersa[k], parametersb[k], parametersc[k]), h);

									if ((ypos > 0) && (ypos < h - bottommargin)) {
										if (rpath.elementCount() == 0) {
											rpath.moveTo(i, ypos);
										}
										else {
											rpath.lineTo(i, ypos);
										}
									}
								}
								QGraphicsPathItem* pathitem;
								if (linecolorstate == 0) {
									pathitem = scene->addPath(rpath, QPen(Qt::gray, 1, Qt::SolidLine));
									pathitem->setZValue(-1);
								}
								else {
									pathitem = scene->addPath(rpath, QPen(colorgroupsvector[k], 1, Qt::SolidLine));
									pathitem->setZValue(-1);
								}
							}
						}
						break;
					case 6:
						if (parametersa.size() == colorgroupsvector.size()) {
							for (size_t k = 0; k < parametersa.size(); k++) {
								QPainterPath rpath;
								for (int i = xmin; i < xmax; i += step) {
									int ypos = getYPositionFromValue(computeGompertzDiff(getValueFromXPosition(i, w), parametersa[k], parametersb[k], parametersc[k], parametersa2[k], parametersb2[k], parametersc2[k]), h);

									if ((ypos > 0) && (ypos < h - bottommargin)) {
										if (rpath.elementCount() == 0) {
											rpath.moveTo(i, ypos);
										}
										else {
											rpath.lineTo(i, ypos);
										}
									}
								}
								QGraphicsPathItem* pathitem;
								if (linecolorstate == 0) {
									pathitem = scene->addPath(rpath, QPen(Qt::gray, 1, Qt::SolidLine));
									pathitem->setZValue(-1);
								}
								else {
									pathitem = scene->addPath(rpath, QPen(colorgroupsvector[k], 1, Qt::SolidLine));
									pathitem->setZValue(-1);
								}
							}
						}
						break;
					case 7:
					case 8:
						if (parametersa.size() == colorgroupsvector.size()) {
							for (size_t k = 0; k < parametersa.size(); k++) {
								QPainterPath rpath;
								for (int i = xmin; i < xmax; i += step) {
									int ypos = getYPositionFromValue(computeLinear(getValueFromXPosition(i, w), parametersa[k], parametersb[k]), h);

									if ((ypos > 0) && (ypos < h - bottommargin)) {
										if (rpath.elementCount() == 0) {
											rpath.moveTo(i, ypos);
										}
										else {
											rpath.lineTo(i, ypos);
										}
									}
								}
								QGraphicsPathItem* pathitem;
								if (linecolorstate == 0) {
									pathitem = scene->addPath(rpath, QPen(Qt::gray, 1, Qt::SolidLine));
									pathitem->setZValue(-1);
								}
								else {
									pathitem = scene->addPath(rpath, QPen(colorgroupsvector[k], 1, Qt::SolidLine));
									pathitem->setZValue(-1);
								}
							}
						}
						break;
					default:
						break;
				}
			}
			else {
				switch (connectiontype) {
					case 0:
						break;
					case 1:
						for (auto& it : colorgroupswithpositions) {
							QPainterPath rpath;
							QColor linecolor;
							linecolor.setNamedColor(it.first.c_str());

							vector<pair<int, int> > rpathvector = it.second;
							offset = colorgroupsxoffsets[it.first];
							if (rpathvector.size() > 1) {
								sort(rpathvector.begin(), rpathvector.end());

								for (int i = 0; i < (int)rpathvector.size(); i++) {
									if (i == 0) {
										rpath.moveTo(rpathvector[i].first + offset, rpathvector[i].second);
									}
									else {
										rpath.lineTo(rpathvector[i].first + offset, rpathvector[i].second);
									}
								}
								QGraphicsPathItem* pathitem;
								if (linecolorstate == 0) {
									pathitem = scene->addPath(rpath, QPen(Qt::gray, 1, Qt::SolidLine));
									pathitem->setZValue(-1);
								}
								else {
									pathitem = scene->addPath(rpath, QPen(linecolor, 1, Qt::SolidLine));
									pathitem->setZValue(-1);
								}
							}
						}
						break;
					case 2:
					case 3:
						if ((parametersa.size() == parametersb.size()) && (parametersa.size() == colorgroupsvector.size())) {
							for (size_t k = 0; k < parametersa.size(); k++) {
								QPainterPath rpath;
								offset = colwidth * columnnumbers[k] + colwidth / 2;
								for (int i = xmin; i < xmax; i += step) {
									int ypos = getYPositionFromValue(computeExpGrowthDecay(getValueFromXPosition(i, w), parametersa[k], parametersb[k]), h);

									if ((ypos > 0) && (ypos < h - bottommargin)) {
										if (rpath.elementCount() == 0) {
											rpath.moveTo(i + offset, ypos);
										}
										else {
											rpath.lineTo(i + offset, ypos);
										}
									}
								}
								QGraphicsPathItem* pathitem;
								if (linecolorstate == 0) {
									pathitem = scene->addPath(rpath, QPen(Qt::gray, 1, Qt::SolidLine));
									pathitem->setZValue(-1);
								}
								else {
									pathitem = scene->addPath(rpath, QPen(colorgroupsvector[k], 1, Qt::SolidLine));
									pathitem->setZValue(-1);
								}
							}
						}
						break;
					case 4:
					case 5:
						if ((parametersa.size() == parametersb.size()) && (parametersa.size() == parametersc.size()) && (parametersa.size() == colorgroupsvector.size())) {
							for (size_t k = 0; k < parametersa.size(); k++) {
								QPainterPath rpath;
								offset = colwidth * columnnumbers[k] + colwidth / 2;
								for (int i = xmin; i < xmax; i += step) {
									int ypos = getYPositionFromValue(computeGompertz(getValueFromXPosition(i, w), parametersa[k], parametersb[k], parametersc[k]), h);

									if ((ypos > 0) && (ypos < h - bottommargin)) {
										if (rpath.elementCount() == 0) {
											rpath.moveTo(i + offset, ypos);
										}
										else {
											rpath.lineTo(i + offset, ypos);
										}
									}
								}
								QGraphicsPathItem* pathitem;
								if (linecolorstate == 0) {
									pathitem = scene->addPath(rpath, QPen(Qt::gray, 1, Qt::SolidLine));
									pathitem->setZValue(-1);
								}
								else {
									pathitem = scene->addPath(rpath, QPen(colorgroupsvector[k], 1, Qt::SolidLine));
									pathitem->setZValue(-1);
								}
							}
						}
						break;
					case 6:
						if ((parametersa.size() == parametersb.size()) && (parametersa.size() == parametersc.size()) && (parametersa.size() == colorgroupsvector.size())) {
							for (size_t k = 0; k < parametersa.size(); k++) {
								QPainterPath rpath;
								offset = colwidth * columnnumbers[k] + colwidth / 2;
								for (int i = xmin; i < xmax; i += step) {
									int ypos = getYPositionFromValue(computeGompertzDiff(getValueFromXPosition(i, w), parametersa[k], parametersb[k], parametersc[k], parametersa2[k], parametersb2[k], parametersc2[k]), h);
								
									if ((ypos > 0) && (ypos < h - bottommargin)) {
										if (rpath.elementCount() == 0) {
											rpath.moveTo(i + offset, ypos);
										}
										else {
											rpath.lineTo(i + offset, ypos);
										}
									}
								}
								QGraphicsPathItem* pathitem;
								if (linecolorstate == 0) {
									pathitem = scene->addPath(rpath, QPen(Qt::gray, 1, Qt::SolidLine));
									pathitem->setZValue(-1);
								}
								else {
									pathitem = scene->addPath(rpath, QPen(colorgroupsvector[k], 1, Qt::SolidLine));
									pathitem->setZValue(-1);
								}
							}
						}
						break;
					case 7:
					case 8:
						if ((parametersa.size() == parametersb.size()) && (parametersa.size() == colorgroupsvector.size())) {
							for (size_t k = 0; k < parametersa.size(); k++) {
								QPainterPath rpath;
								offset = colwidth * columnnumbers[k] + colwidth / 2;
								for (int i = xmin; i < xmax; i += step) {
									int ypos = getYPositionFromValue(computeLinear(getValueFromXPosition(i, w), parametersa[k], parametersb[k]), h);

									if ((ypos > 0) && (ypos < h - bottommargin)) {
										if (rpath.elementCount() == 0) {
											rpath.moveTo(i + offset, ypos);
										}
										else {
											rpath.lineTo(i + offset, ypos);
										}
									}
								}
								QGraphicsPathItem* pathitem;
								if (linecolorstate == 0) {
									pathitem = scene->addPath(rpath, QPen(Qt::gray, 1, Qt::SolidLine));
									pathitem->setZValue(-1);
								}
								else {
									pathitem = scene->addPath(rpath, QPen(colorgroupsvector[k], 1, Qt::SolidLine));
									pathitem->setZValue(-1);
								}
							}
						}
						break;
					default:
						break;
				}
			}

		}

		if (!hidelabels) {

			usedtextitems.clear();

			for (int i = (int)datax.size() - 1; i >= 0; i--) {

				switch (graphitemtype) {
					case 0:
						xval = getXPositionFromValue(datatimevalues[i], w);
						yval = getYPositionFromValue(datax[i], h);
						break;
					case 1:
						xval = getXPositionFromValue(datatimevalues[i], w);
						yval = getYPositionFromValue(datax[i], h);
						break;
					case 2:
						xval = getXPositionFromValue(datatimevalues[i], w);
						yval = getYPositionFromValue(dataxmedian[i], h);
						break;
					default:
						break;
				}

				if ((xval >= xmin) && (xval <= xmax) && (yval >= topmargin) && (yval <= h - bottommargin)) {
					graphlabel = datagroups[i];
					simpletext = scene->addSimpleText(graphlabel.c_str(), myFont);

					if (graphitemtype == 0) {
						simpletext->setPos(QPointF(xval + 10, yval - 5));
					}
					else {
						simpletext->setPos(QPointF(xval + 10 + colwidth * columnnumbers[i] + colwidth / 2, yval - 16));
					}

					simpletext->setZValue(1);

					for (auto& it : usedtextitems) {
						if (simpletext->collidesWithItem(it, Qt::IntersectsItemBoundingRect)) {
							scene->removeItem(simpletext);
							simpletext = 0;
							break;
						}
					}

					if (simpletext) {
						usedtextitems.append(simpletext);
					}
				}
			}

		}

	}

	scene->removeItem(zoomgroup);
	scene->removeItem(cursorsimpletextitem);

	if (calledbyresizeevent) {
		oldwidth.push_back(origwidth);
		oldheight.push_back(origheight);
	}
	else {
		oldwidth.clear();
		oldheight.clear();
	}

	bool blocksignal = false;
	// detection of cyclic calls redrawScene<->resizeEvent
	if ((oldwidth.size() == 4) && (oldheight.size() == 4)) {
		if ((oldwidth[3] == oldwidth[1]) && (oldheight[3] == oldheight[1]) && (oldwidth[2] == oldwidth[0]) && (oldheight[2] == oldheight[0])) {
			blocksignal = true;
		}
	}
	
	if (blocksignal) {
		scene->blockSignals(true);
	}
	
	scene->setSceneRect(scene->itemsBoundingRect());
	
	if (blocksignal) {
		scene->blockSignals(false);
	}

	zoomgroup->setVisible(false);
	scene->addItem(zoomgroup);

	cursorsimpletextitem->setVisible(false);
	scene->addItem(cursorsimpletextitem);

	while (oldwidth.size() > 3) {
		oldwidth.pop_front();
	}

	while (oldheight.size() > 3) {
		oldheight.pop_front();
	}

	calledbyresizeevent = false;
}


void cCalibrationChartScene::updateZoomGroup() {
	qreal rx1, rx2, ry1, ry2;
	QFont myFont("Arial", 8);

	if (currentx < pressedx) {
		rx1 = currentx;
		rx2 = pressedx;
	}
	else {
		rx1 = pressedx;
		rx2 = currentx;
	}

	if (currenty < pressedy) {
		ry1 = currenty;
		ry2 = pressedy;
	}
	else {
		ry1 = pressedy;
		ry2 = currenty;
	}

	zoomrect->setPen(QPen(Qt::black, 1, Qt::DashLine));
	zoomrect->setRect(QRectF(QPointF(rx1, ry1), QPointF(rx2, ry2)));
		
	QString qstr = "x: ";
	qstr += QString::number(getValueFromXPosition((pressedx < currentx)?pressedx:currentx, origwidth));
	qstr += "-";
	qstr += QString::number(getValueFromXPosition((pressedx < currentx)?currentx:pressedx, origwidth));
	qstr += "\ndiff: ";
	qstr += QString::number(getValueFromXPosition((pressedx < currentx)?currentx:pressedx, origwidth) - getValueFromXPosition((pressedx < currentx)?pressedx:currentx, origwidth));
		
	zoomsimpletextitem->setFont(myFont);
	zoomsimpletextitem->setText(qstr);
	zoomsimpletextitem->setPos(QPointF(pressedx, pressedy - 2));

	zoomgroup->setVisible(true);
}


void cCalibrationChartScene::calculateMinMaxXValue() {
	if (pressedx < leftmargin) {
		pressedx = leftmargin;
	}

	if (pressedx > origwidth - rightmargin) {
		pressedx = origwidth - rightmargin;
	}

	if (currentx < leftmargin) {
		currentx = leftmargin;
	}

	if (currentx > origwidth - rightmargin) {
		currentx = origwidth - rightmargin;
	}

	double tmpminvalue = getValueFromXPosition((pressedx < currentx) ? pressedx : currentx, origwidth);
	double tmpmaxvalue = getValueFromXPosition((pressedx < currentx) ? currentx : pressedx, origwidth);

	if (enablemousexvalueselection) {
		minxvalue = tmpminvalue;
		maxxvalue = tmpmaxvalue;
	}
	else {
		if (pressedx > currentx) {
			minxvalue = min(minxvalue + tmpmaxvalue - tmpminvalue, (double)LLONG_MAX /* 1000000.0 */);
			maxxvalue = min(maxxvalue + tmpmaxvalue - tmpminvalue, (double)LLONG_MAX /* 1000000.0 */);
		}
		else {
			minxvalue = max(0.0, minxvalue - tmpmaxvalue + tmpminvalue);
			maxxvalue = max(0.0, maxxvalue - tmpmaxvalue + tmpminvalue);
		}
	}
}


double cCalibrationChartScene::getMaximumYValue() {
	double maxyvalue;
	double tmp;
	double step;

	if (graphtype == 0) {
		return cala * maxxvalue + calb;
	}
	else {
		maxyvalue = 0;

		switch (graphitemtype) {
			case 0:
				for (size_t i = 0; i < datax.size(); i++) {
					if ((datax[i] + dataxsd[i] > maxyvalue) && (datatimevalues[i] >= minxvalue) && (datatimevalues[i] <= maxxvalue)) {
						maxyvalue = datax[i] + dataxsd[i];
					}
				}
				break;
			case 1:
				for (size_t i = 0; i < datax.size(); i++) {
					if ((datax[i] + dataxsd[i] > maxyvalue) && (datatimevalues[i] >= minxvalue) && (datatimevalues[i] <= maxxvalue)) {
						maxyvalue = datax[i] + dataxsd[i];
					}
				}
				break;
			case 2:
				for (size_t i = 0; i < dataxmedianmax.size(); i++) {
					if ((dataxmedianmax[i] > maxyvalue) && (datatimevalues[i] >= minxvalue) && (datatimevalues[i] <= maxxvalue)) {
						maxyvalue = dataxmedianmax[i];
					}
				}
				break;
			default:
				break;
		}

		if ((connectiontype == 4) || (connectiontype == 5)) {
			for (size_t i = 0; i < parametersa.size(); i++) {
				tmp = computeGompertz(maxxvalue, parametersa[i], parametersb[i], parametersc[i]) * 1.05;
				tmp = max(tmp, computeGompertz(minxvalue, parametersa[i], parametersb[i], parametersc[i]));
				if (tmp > maxyvalue) {
					maxyvalue = tmp;
				}
			}
		}

		if (connectiontype == 6) {
			step = (maxxvalue - minxvalue) / 100.0;
			for (size_t i = 0; i < parametersa.size(); i++) {
				if (step > 0) {
					for (double j = minxvalue; j <= maxxvalue; j += step) {
						tmp = computeGompertzDiff(j, parametersa[i], parametersb[i], parametersc[i], parametersa2[i], parametersb2[i], parametersc2[i]) * 1.05;
						if (tmp > maxyvalue) {
							maxyvalue = tmp;
						}
					}
				}
			}
		}
	}

	// fixed to see the top of SD line in the graph
	return maxyvalue * 1.05;
}


void cCalibrationChartScene::zoomIn() {
	if (currentscale < 32) {
		currentscale += factor;
		setMatrix(originalmatrix);
		scale(currentscale, currentscale);
		verticalScrollBar()->setSliderPosition(verticalScrollBar()->maximum());
	}
}


void cCalibrationChartScene::zoomOut() {
	if (currentscale > 1) {
		currentscale -= factor;
		setMatrix(originalmatrix);
		scale(currentscale, currentscale);
		verticalScrollBar()->setSliderPosition(verticalScrollBar()->maximum());
	}
}


void cCalibrationChartScene::normalSize() {
	currentscale = 1;
	setMatrix(originalmatrix);
	verticalScrollBar()->setSliderPosition(verticalScrollBar()->maximum());
}


void cCalibrationChartScene::setXValueInterval(double minxvalue, double maxxvalue) {
	if (maxxvalue < minxvalue) {
		double tmp = maxxvalue;
		maxxvalue = minxvalue;
		minxvalue = tmp;
	}

	this->minxvalue = std::max(0.0, minxvalue);
	this->maxxvalue = std::min(maxxvalue, (double)LLONG_MAX /* 1000000.0 */);
	emit updateXValueInterval(this->minxvalue, this->maxxvalue);

	redrawScene();
	viewport()->update();
}


void cCalibrationChartScene::resetXValueInterval() {
	minxvalue = 0;
	if (graphtype == 0) {
		maxxvalue = getMaximumConcentration();
		if (maxxvalue == 0) {
			maxxvalue = 1000;
		}
	}
	else {
		maxxvalue = (double)getMaximumCollectionTime();
		if (maxxvalue == 0) {
			maxxvalue = 240;
		}
	}

	emit updateXValueInterval(minxvalue, maxxvalue);

	redrawScene();
}


//void cCalibrationChartScene::enableMouseXValueSelectionTool(bool enable) {
//	enablemousexvalueselection = enable;
//	pressedx = -1;
//	pressedy = -1;
//
//	redrawScene();
//}

