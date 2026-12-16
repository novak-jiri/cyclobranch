#include "gui/cDefineCalibrationWidget.h"

#include <QScrollArea>
#include <QVBoxLayout>
#include <QGridLayout>
#include <QLabel>
#include <QListWidget>
#include <QCheckBox>
#include <QLineEdit>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QPushButton>
#include <QComboBox>
#include <QKeyEvent>
#include <QIcon>
#include <QMessageBox>
#include <QFormLayout>
#include <QFileDialog>
#include <QSettings>
#include <QColorDialog>


cColorWidget::cColorWidget(QColor defaultcolor, QColor* lastusedcolor) {
	colorButton = new QPushButton();
	colorButton->setFixedSize(QSize(13, 13));
	
	setColor(defaultcolor);

	vlayout = new QVBoxLayout();
	vlayout->addWidget(colorButton);
	vlayout->setContentsMargins(0, 0, 0, 0);
	
	setLayout(vlayout);

	connect(colorButton, SIGNAL(released()), this, SLOT(openDialog()));

	this->lastusedcolor = lastusedcolor;
}


QColor cColorWidget::getColor() {
	return currentcolor;
}


void cColorWidget::setColor(QColor color) {
	QString qs = "QPushButton { border: none; background-color : ";
	qs += color.name();
	qs += " }";
	colorButton->setStyleSheet(qs);
	currentcolor = color;
}


cColorWidget::~cColorWidget() {
	delete colorButton;
	delete vlayout;
}


void cColorWidget::mouseReleaseEvent(QMouseEvent *event) {
	if (event->button() == Qt::RightButton) {
		if (lastusedcolor) {
			if (lastusedcolor->isValid()) {
				setColor(*lastusedcolor);
			}
		}
	}
}


void cColorWidget::openDialog() {
	QColor selectedcolor = QColorDialog::getColor(currentcolor, this);
	if (selectedcolor.isValid()) {
		setColor(selectedcolor);
		if (lastusedcolor) {
			*lastusedcolor = selectedcolor;
		}
	}
}


cDefineCalibrationWidget::cDefineCalibrationWidget() {
	editorname = "Define Metadata for Calibration/Metabolic Curve";

	setWindowTitle(editorname);
	setWindowIcon(QIcon(":/images/icons/features.png"));

	vlayout = new QVBoxLayout();
	filelistwidget = new QWidget();

	gridlayout = new QGridLayout();

	uselabel = new QLabel("Use: ");
	colorlabel = new QLabel("Color: ");
	filelabel = new QLabel("Filename: ");
	datatypelabel = new QLabel("Data Type: ");
	grouplabel = new QLabel("Group: ");
	concentrationlabel = new QLabel("Concentration: ");
	dilutionlabel = new QLabel("Dilution Factor: ");
	additionalmultiplierlabel = new QLabel("Additional Multiplier: ");
	timelabel = new QLabel("Time: ");

	filelistwidget->setLayout(gridlayout);

	compoundslabel = new QLabel("Ion Types: ");
	compoundslist = new QListWidget();
	compoundslist->setSelectionMode(QAbstractItemView::MultiSelection);
	compoundslist->setMinimumHeight(250);
	compoundslayout = new QVBoxLayout();
	compoundswidget = new QWidget();

	compoundslayout->addWidget(compoundslabel);
	compoundslayout->addWidget(compoundslist);
	compoundswidget->setLayout(compoundslayout);

	equationcombobox = new QComboBox();
	equationcombobox->setToolTip("Select the type of equation to estimate its parameters.");
	equationcombobox->setSizeAdjustPolicy(QComboBox::AdjustToContents);
	equationcombobox->addItem("Automatic mode (y = a*x)");
	equationcombobox->addItem("Automatic mode (y = a*x + b)");
	equationcombobox->addItem("Enter parameters manually");

	connect(equationcombobox, SIGNAL(currentIndexChanged(int)), this, SLOT(equationChanged(int)));

	doublespinboxa = new QDoubleSpinBox();
	doublespinboxa->setRange(-DBL_MAX, DBL_MAX);
	doublespinboxa->setDecimals(6);
	doublespinboxa->setValue(1);
	doublespinboxa->setDisabled(true);
	doublespinboxa->setToolTip("Enter the value of 'a' in the calibration curve 'y = a*x + b'.");

	doublespinboxb = new QDoubleSpinBox();
	doublespinboxb->setRange(-DBL_MAX, DBL_MAX);
	doublespinboxb->setDecimals(6);
	doublespinboxb->setValue(1);
	doublespinboxb->setDisabled(true);
	doublespinboxb->setToolTip("Enter the value of 'b' in the calibration curve 'y = a*x + b'.");

	eiccombobox = new QComboBox();
	eiccombobox->setToolTip("Select a method for construction of extracted ion chromatogram.\nHighest Peak = Intensity of the highest peak of a given ion in every spectrum is used.\nAll isotopes = Sums of intensities of all isotopes of a given ion in every spectrum are used.");
	eiccombobox->setSizeAdjustPolicy(QComboBox::AdjustToContents);
	eiccombobox->addItem("Highest Peak (e.g., 12C)");
	eiccombobox->addItem("All Isotopes (e.g., sum of 12C + 13C + 13C2 + ...)");

	peakshapecombobox = new QComboBox();
	peakshapecombobox->setToolTip("Select chromatographic peak shape to be used for area and concentration calculations:\nGaussian = basic Gaussian function,\nex-Gaussian (tailing) = Exponentially Modified Gaussian for chromatographic peaks with tailing,\nex-Gaussian (fronting) = Exponentially Modified Gaussian for chromatographic peaks with fronting.");
	peakshapecombobox->setSizeAdjustPolicy(QComboBox::AdjustToContents);
	peakshapecombobox->addItem("Gaussian");
	peakshapecombobox->addItem("ex-Gaussian (tailing)");
	peakshapecombobox->addItem("ex-Gaussian (fronting)");

	standardcomboboxes.resize(internalstandardscount);
	for (size_t i = 0; i < standardcomboboxes.size(); i++) {
		standardcomboboxes[i] = new QComboBox();
		if (i == 0) {
			standardcomboboxes[i]->setToolTip("Select compound standard.");
		}
		else {
			standardcomboboxes[i]->setToolTip("Select additional standard (the peak area is added to the peak area of the first standard).");
		}
		standardcomboboxes[i]->setSizeAdjustPolicy(QComboBox::AdjustToContents);
	}

	forcevaluecombobox = new QComboBox();
	forcevaluecombobox->setToolTip("Select what to do if a chromatographic peak shape does not fit.");
	forcevaluecombobox->setSizeAdjustPolicy(QComboBox::AdjustToContents);
	forcevaluecombobox->addItem("Mark as DETECTED");
	forcevaluecombobox->addItem("Try to force a value");

	replicatescombobox = new QComboBox();
	replicatescombobox->setToolTip("Visualize biological and technical replicates separately or merge them using sample collection time (in the 'View Metabolic Curve' window).\nTechnical replicates = the same color at the same sample collection time.\nBiological replicates = different colors at the same sample collection time.");
	replicatescombobox->setSizeAdjustPolicy(QComboBox::AdjustToContents);
	replicatescombobox->addItem("Visualize biological and technical replicates separately");
	replicatescombobox->addItem("Merge biological and technical replicates using sample collection time");

	formlayout = new QFormLayout();
	formwidget = new QWidget();

	formlayout->addRow(tr("Equation: "), equationcombobox);
	formlayout->addRow(tr("a: "), doublespinboxa);
	formlayout->addRow(tr("b: "), doublespinboxb);
	formlayout->addRow(tr("Extracted Ion Chromatogram: "), eiccombobox);
	formlayout->addRow(tr("Peak Shape: "), peakshapecombobox);
	for (int i = 0; i < (int)standardcomboboxes.size(); i++) {
		QString lab = "Standard ";
		lab += QVariant(i + 1).toString();
		lab += ": ";
		formlayout->addRow(tr(lab.toStdString().c_str()), standardcomboboxes[i]);
	}
	formlayout->addRow(tr("If the Shape Does Not Fit: "), forcevaluecombobox);
	formlayout->addRow(tr("Replicates: "), replicatescombobox);
	formwidget->setLayout(formlayout);

	clearionsbutton = new QPushButton("Clear Ions");
	selectpreviousionbutton = new QPushButton("Previous Ion");
	selectnextionbutton = new QPushButton("Next Ion");
	okbutton = new QPushButton("Ok");
	cancelbutton = new QPushButton("Cancel");
	applybutton = new QPushButton("Apply");
	loadmetadatabutton = new QPushButton("Load");
	savemetadatabutton = new QPushButton("Save");
	savemetadataasbutton = new QPushButton("Save As...");
	buttonslayout = new QHBoxLayout();
	buttonswidget = new QWidget();

	buttonslayout->addWidget(clearionsbutton);
	buttonslayout->addWidget(selectpreviousionbutton);
	buttonslayout->addWidget(selectnextionbutton);
	buttonslayout->addStretch(1);
	buttonslayout->addWidget(okbutton);
	buttonslayout->addWidget(cancelbutton);
	buttonslayout->addWidget(applybutton);
	buttonslayout->addWidget(loadmetadatabutton);
	buttonslayout->addWidget(savemetadatabutton);
	buttonslayout->addWidget(savemetadataasbutton);
	buttonswidget->setLayout(buttonslayout);

	connect(clearionsbutton, SIGNAL(released()), this, SLOT(clearIonsButtonReleased()));
	connect(selectpreviousionbutton, SIGNAL(released()), this, SLOT(selectPreviousIonButtonReleased()));
	connect(selectnextionbutton, SIGNAL(released()), this, SLOT(selectNextIonButtonReleased()));
	connect(okbutton, SIGNAL(released()), this, SLOT(okButtonReleased()));
	connect(cancelbutton, SIGNAL(released()), this, SLOT(cancelButtonReleased()));
	connect(applybutton, SIGNAL(released()), this, SLOT(applyButtonReleased()));
	connect(loadmetadatabutton, SIGNAL(released()), this, SLOT(loadMetadata()));
	connect(savemetadatabutton, SIGNAL(released()), this, SLOT(saveMetadata()));
	connect(savemetadataasbutton, SIGNAL(released()), this, SLOT(saveMetadataAs()));

	vlayout->addWidget(filelistwidget);
	vlayout->addWidget(compoundswidget);
	vlayout->addWidget(formwidget);
	vlayout->addWidget(buttonswidget);
	vlayout->addStretch(1);

	scrollwidget = new QWidget();
	scrollwidget->setLayout(vlayout);

	scrollarea = new QScrollArea();
	scrollarea->setWidgetResizable(true);
	scrollarea->setFrameShape(QFrame::NoFrame);
	scrollarea->setWidget(scrollwidget);

	scrolllayout = new QVBoxLayout();
	scrolllayout->addWidget(scrollarea);

	setLayout(scrolllayout);

	resize(750, defaultwinsizey);

	internalusedvector.clear();
	internalcolorsvector.clear();
	internalfilenames.clear();
	internaldatatypesvector.clear();
	internalgroupsvector.clear();
	internalconcentrationsvector.clear();
	internaldilutionsvector.clear();
	internaladditionalmultipliersvector.clear();
	internaltimesvector.clear();

	internalcompounds.clear();
	internalselectedionsvector.clear();

	internalequationtype = 0;
	internala = 1;
	internalb = 0;
	internaleictype = 0;
	internalpeakshape = 0;
	internalstandards.resize(internalstandardscount, 0);
	internalforcevalue = 0;
	internalreplicates = 0;

	layersfileloaded = false;
	saveascalled = false;

	lastusedcolor = QColor(0, 0, 255);
}


cDefineCalibrationWidget::~cDefineCalibrationWidget() {
	delete uselabel;
	delete colorlabel;
	delete filelabel;
	delete datatypelabel;
	delete grouplabel;
	delete concentrationlabel;
	delete dilutionlabel;
	delete additionalmultiplierlabel;
	delete timelabel;

	for (auto& it : checkboxes) {
		delete it;
	}

	for (auto& it : colorwidgets) {
		delete it;
	}

	for (auto& it : lineedits) {
		delete it;
	}

	for (auto& it : comboboxes) {
		delete it;
	}

	for (auto& it : groupnames) {
		delete it;
	}

	for (auto& it : concentrationdoublespinboxes) {
		delete it;
	}

	for (auto& it : dilutiondoublespinboxes) {
		delete it;
	}

	for (auto& it : additionalmultiplierdoublespinboxes) {
		delete it;
	}

	for (auto& it : timespinboxes) {
		delete it;
	}

	delete gridlayout;
	delete filelistwidget;

	delete compoundslabel;
	delete compoundslist;
	delete compoundslayout;
	delete compoundswidget;

	delete equationcombobox;
	delete doublespinboxa;
	delete doublespinboxb;
	delete eiccombobox;
	delete peakshapecombobox;

	for (auto& it : standardcomboboxes) {
		delete it;
	}

	delete forcevaluecombobox;
	delete replicatescombobox;

	delete formlayout;
	delete formwidget;

	delete clearionsbutton;
	delete selectpreviousionbutton;
	delete selectnextionbutton;
	delete okbutton;
	delete cancelbutton;
	delete applybutton;
	delete loadmetadatabutton;
	delete savemetadatabutton;
	delete savemetadataasbutton;
	delete buttonslayout;
	delete buttonswidget;

	delete vlayout;

	delete scrollwidget;
	delete scrollarea;
	delete scrolllayout;
}


void cDefineCalibrationWidget::closeEvent(QCloseEvent *event) {
	closeWindow();
	event->accept();
}


void cDefineCalibrationWidget::prepareWidget(vector<string>& filenames, vector<string>& compounds) {
	delete uselabel;
	delete colorlabel;
	delete filelabel;
	delete datatypelabel;
	delete grouplabel;
	delete concentrationlabel;
	delete dilutionlabel;
	delete additionalmultiplierlabel;
	delete timelabel;

	for (auto& it : checkboxes) {
		delete it;
	}

	for (auto& it : colorwidgets) {
		delete it;
	}

	for (auto& it : lineedits) {
		delete it;
	}

	for (auto& it : comboboxes) {
		delete it;
	}

	for (auto& it : groupnames) {
		delete it;
	}

	for (auto& it : concentrationdoublespinboxes) {
		delete it;
	}

	for (auto& it : dilutiondoublespinboxes) {
		delete it;
	}

	for (auto& it : additionalmultiplierdoublespinboxes) {
		delete it;
	}

	for (auto& it : timespinboxes) {
		delete it;
	}

	checkboxes.clear();
	colorwidgets.clear();
	lineedits.clear();
	comboboxes.clear();
	groupnames.clear();
	concentrationdoublespinboxes.clear();
	dilutiondoublespinboxes.clear();
	additionalmultiplierdoublespinboxes.clear();
	timespinboxes.clear();

	delete gridlayout;

	bool loadfiles = compareStringVectors(internalfilenames, filenames) &&
		(filenames.size() == internalusedvector.size()) &&
		(filenames.size() == internalcolorsvector.size()) &&
		(filenames.size() == internaldatatypesvector.size()) &&
		(filenames.size() == internalgroupsvector.size()) &&
		(filenames.size() == internalconcentrationsvector.size()) &&
		(filenames.size() == internaldilutionsvector.size()) &&
		(filenames.size() == internaladditionalmultipliersvector.size()) &&
		(filenames.size() == internaltimesvector.size());

	bool loadcompounds = compareStringVectors(internalcompounds, compounds) && (compounds.size() == internalselectedionsvector.size());

	if (!loadfiles) {
		internalusedvector.clear();
		internalcolorsvector.clear();
		internalfilenames = filenames;
		internaldatatypesvector.clear();
		internalgroupsvector.clear();
		internalconcentrationsvector.clear();
		internaldilutionsvector.clear();
		internaladditionalmultipliersvector.clear();
		internaltimesvector.clear();

		internalcompounds = compounds;
		internalselectedionsvector.clear();

		internalequationtype = 0;
		internala = 1;
		internalb = 0;
		internaleictype = 0;
		internalpeakshape = 0;
		for (size_t i = 0; i < internalstandards.size(); i++) {
			internalstandards[i] = 0;
		}
		internalforcevalue = 0;
		internalreplicates = 0;
	}
	else {
		if (!loadcompounds) {
			internalcompounds = compounds;
			internalselectedionsvector.clear();

			for (size_t i = 0; i < internalstandards.size(); i++) {
				internalstandards[i] = 0;
			}
		}
	}

	gridlayout = new QGridLayout();
	filelistwidget->setLayout(gridlayout);

	uselabel = new QLabel("Use: ");
	colorlabel = new QLabel("Color: ");
	filelabel = new QLabel("Filename: ");
	datatypelabel = new QLabel("Data Type: ");
	grouplabel = new QLabel("Group Name: ");
	concentrationlabel = new QLabel("Concentration: ");
	dilutionlabel = new QLabel("Dilution Factor: ");
	additionalmultiplierlabel = new QLabel("Additional Multiplier: ");
	timelabel = new QLabel("Sample Collection Time: ");

	gridlayout->addWidget(uselabel, 0, 0, 1, 1);
	gridlayout->addWidget(colorlabel, 0, 1, 1, 1);
	gridlayout->addWidget(filelabel, 0, 2, 1, 10);
	gridlayout->addWidget(datatypelabel, 0, 12, 1, 2);
	gridlayout->addWidget(grouplabel, 0, 14, 1, 10);
	gridlayout->addWidget(concentrationlabel, 0, 24, 1, 1);
	gridlayout->addWidget(dilutionlabel, 0, 25, 1, 1);
	gridlayout->addWidget(additionalmultiplierlabel, 0, 26, 1, 1);
	gridlayout->addWidget(timelabel, 0, 27, 1, 1);

	int size = (int)filenames.size();
	for (int i = 0; i < size; i++) {
		QCheckBox* checkbox = new QCheckBox();
		checkbox->setChecked(true);
		checkboxes.push_back(checkbox);

		cColorWidget* colorwidget = new cColorWidget(QColor(0, 0, 255), &lastusedcolor);
		colorwidgets.push_back(colorwidget);

		QLineEdit* lineedit = new QLineEdit();
		lineedit->setText(filenames[i].c_str());
		lineedit->setDisabled(true);
		lineedits.push_back(lineedit);

		QComboBox* combobox = new QComboBox();
		combobox->addItem("Sample");
		combobox->addItem("Calibration");
		comboboxes.push_back(combobox);

		connect(combobox, SIGNAL(currentIndexChanged(int)), this, SLOT(dataTypeChanged(int)));

		QLineEdit* groupname = new QLineEdit();
		groupname->setText(QVariant(i + 1).toString());
		groupname->setToolTip("Enter a group name. Rows with the same group name form a group of technical replicates and the results are averaged.");
		groupnames.push_back(groupname);

		QDoubleSpinBox* concentrationdoublespinbox = new QDoubleSpinBox();
		concentrationdoublespinbox->setToolTip("Enter the concentration of compound in corresponding dataset. Units are dataset dependent. Multiple datasets can have the same value (results are averaged).");
		concentrationdoublespinbox->setDecimals(3);
		concentrationdoublespinbox->setRange(0, (double)(LLONG_MAX / 1000));
		concentrationdoublespinbox->setSingleStep(1);
		concentrationdoublespinboxes.push_back(concentrationdoublespinbox);

		QDoubleSpinBox* dilutiondoublespinbox = new QDoubleSpinBox();
		dilutiondoublespinbox->setToolTip("Enter a dilution factor. The default value is 1.");
		dilutiondoublespinbox->setDecimals(3);
		dilutiondoublespinbox->setRange(0, 1000000);
		dilutiondoublespinbox->setSingleStep(1);
		dilutiondoublespinboxes.push_back(dilutiondoublespinbox);
		dilutiondoublespinbox->setValue(1);

		QDoubleSpinBox* additionalmultiplierdoublespinbox = new QDoubleSpinBox();
		additionalmultiplierdoublespinbox->setToolTip("Enter an additional multiplier value. The default value is 1.");
		additionalmultiplierdoublespinbox->setDecimals(9);
		additionalmultiplierdoublespinbox->setRange(0.000000001, 1000000000);
		additionalmultiplierdoublespinbox->setSingleStep(1);
		additionalmultiplierdoublespinboxes.push_back(additionalmultiplierdoublespinbox);
		additionalmultiplierdoublespinbox->setValue(1);

		QSpinBox* timespinbox = new QSpinBox();
		timespinbox->setToolTip("Enter the sample collection time if applicable. Items with the same number form a group of technical replicates and the results are averaged.");
		timespinbox->setRange(0, 1000000000);
		timespinbox->setSingleStep(1);
		timespinboxes.push_back(timespinbox);
		timespinbox->setValue(0);

		concentrationdoublespinbox->setDisabled(true);

		// changes in gridlayout affect loadMetadata and saveMetadata
		gridlayout->addWidget(checkbox, i + 1, 0, 1, 1);
		gridlayout->addWidget(colorwidget, i + 1, 1, 1, 1);
		gridlayout->addWidget(lineedit, i + 1, 2, 1, 10);
		gridlayout->addWidget(combobox, i + 1, 12, 1, 2);
		gridlayout->addWidget(groupname, i + 1, 14, 1, 10);
		gridlayout->addWidget(concentrationdoublespinbox, i + 1, 24, 1, 1);
		gridlayout->addWidget(dilutiondoublespinbox, i + 1, 25, 1, 1);
		gridlayout->addWidget(additionalmultiplierdoublespinbox, i + 1, 26, 1, 1);
		gridlayout->addWidget(timespinbox, i + 1, 27, 1, 1);

		if (loadfiles) {
			checkbox->setChecked(internalusedvector[i]);
			colorwidget->setColor(internalcolorsvector[i]);
			combobox->setCurrentIndex(internaldatatypesvector[i]);
			groupname->setText(internalgroupsvector[i].c_str());
			concentrationdoublespinbox->setValue(internalconcentrationsvector[i]);
			dilutiondoublespinbox->setValue(internaldilutionsvector[i]);
			additionalmultiplierdoublespinbox->setValue(internaladditionalmultipliersvector[i]);
			timespinbox->setValue(internaltimesvector[i]);
		}
		else {
			internalusedvector.push_back(checkbox->isChecked());
			internalcolorsvector.push_back(colorwidget->getColor());
			internaldatatypesvector.push_back(combobox->currentIndex());
			internalgroupsvector.push_back(groupname->text().toStdString());
			internalconcentrationsvector.push_back(concentrationdoublespinbox->value());
			internaldilutionsvector.push_back(dilutiondoublespinbox->value());
			internaladditionalmultipliersvector.push_back(additionalmultiplierdoublespinbox->value());
			internaltimesvector.push_back(timespinbox->value());
		}
	}

	compoundslist->clear();

	for (size_t i = 0; i < standardcomboboxes.size(); i++) {
		standardcomboboxes[i]->clear();
		standardcomboboxes[i]->addItem("None");

		size = (int)compounds.size();
		for (int j = 0; j < size; j++) {
			if (i == 0) {
				compoundslist->addItem(compounds[j].c_str());

				if (loadfiles && loadcompounds) {
					compoundslist->item(j)->setSelected(internalselectedionsvector[j]);
				}
				else {
					internalselectedionsvector.push_back(false);
				}
			}

			standardcomboboxes[i]->addItem(compounds[j].c_str());
		}
	}

	equationcombobox->setCurrentIndex(internalequationtype);
	doublespinboxa->setValue(internala);
	doublespinboxb->setValue(internalb);
	eiccombobox->setCurrentIndex(internaleictype);
	peakshapecombobox->setCurrentIndex(internalpeakshape);
	for (size_t i = 0; i < internalstandards.size(); i++) {
		standardcomboboxes[i]->setCurrentIndex(internalstandards[i]);
	}
	forcevaluecombobox->setCurrentIndex(internalforcevalue);
	replicatescombobox->setCurrentIndex(internalreplicates);
}


void cDefineCalibrationWidget::getData(vector<int>& usedvector, vector<QColor>& colorsvector, vector<int>& datatypesvector, vector<string>& groupsvector, vector<double>& concentrationsvector, vector<double>& dilutionsvector, vector<double>& additionalmultipliersvector, vector<int>& timesvector, vector<int>& selectedionsvector, int& equationtype, double& manuala, double& manualb, int& eictype, int& peakshape, vector<int>& standards, int& forcevalue, int& replicates) {
	usedvector = internalusedvector;
	colorsvector = internalcolorsvector;
	datatypesvector = internaldatatypesvector;
	groupsvector = internalgroupsvector;
	concentrationsvector = internalconcentrationsvector;
	dilutionsvector = internaldilutionsvector;
	additionalmultipliersvector = internaladditionalmultipliersvector;
	timesvector = internaltimesvector;
	selectedionsvector = internalselectedionsvector;

	equationtype = internalequationtype;
	manuala = internala;
	manualb = internalb;
	eictype = internaleictype;
	peakshape = internalpeakshape;
	standards = internalstandards;
	forcevalue = internalforcevalue;
	replicates = internalreplicates;
}


void cDefineCalibrationWidget::showMetabolicCurve(int item) {
	if (item < compoundslist->count()) {
		clearIonsButtonReleased();
		compoundslist->item(item)->setSelected(true);
		applyButtonReleased();
	}
}


void cDefineCalibrationWidget::keyPressEvent(QKeyEvent *event) {
    if (event->key() == Qt::Key_Escape) {
		hide();
    }

	if (event->key() == Qt::Key_F1) {
		#if OS_TYPE == WIN
			QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo("docs/html/annotatedfeatures.html").absoluteFilePath()));
		#else
			QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(installdir + "docs/html/annotatedfeatures.html").absoluteFilePath()));
		#endif
	}

	event->accept();
}


void cDefineCalibrationWidget::closeWindow() {
	QMessageBox::StandardButton reply;
	reply = QMessageBox::question(this, editorname, "Save metadata changes ?", QMessageBox::Yes | QMessageBox::No);

	if (reply == QMessageBox::Yes) {
		saveascalled = true;
		saveMetadata();
	}

	hide();
}


bool cDefineCalibrationWidget::applyButtonReleased() {
	long long firstvalue = -1;
	bool allzeros = true;
	int size;

	QColor color;
	string groupname;
	double dilutionval;
	double additionalmultiplierval;
	int timeval;

	long long concentrationval;

	map<string, QColor> groupcolor;
	map<string, double> groupdilution;
	map<string, double> groupadditionalmultiplier;
	map<string, int> grouptime;
	
	map<long long, QColor> concentrationcolor;

	if (equationcombobox->currentIndex() < 2) {

		size = (int)checkboxes.size();
		for (int i = 0; i < size; i++) {
			if (checkboxes[i]->isChecked() && (comboboxes[i]->currentIndex() == 1)) {
				if (firstvalue == -1) {
					firstvalue = (long long)(concentrationdoublespinboxes[i]->value() * 1000.0);
				}
				else {
					if (firstvalue != (long long)(concentrationdoublespinboxes[i]->value() * 1000.0)) {
						allzeros = false;
						break;
					}
				}
			}
		}

		if (allzeros) {
			QMessageBox msgBox;
			QString errstr = "At least two different values of concentration must be defined !";
			msgBox.setText(errstr);
			msgBox.exec();
			return false;
		}

	}
	else {

		if (doublespinboxa->value() == 0) {
			QMessageBox msgBox;
			QString errstr = "The parameter 'a' cannot be zero !";
			msgBox.setText(errstr);
			msgBox.exec();
			return false;
		}

	}

	bool kineticsdata = false;
	int firsttimevalue = -1;

	size = (int)checkboxes.size();
	for (int i = 0; i < size; i++) {

		if (checkboxes[i]->isChecked()) {

			if (comboboxes[i]->currentIndex() == 0) {

				color = colorwidgets[i]->getColor();
				groupname = groupnames[i]->text().toStdString();
				dilutionval = dilutiondoublespinboxes[i]->value();
				additionalmultiplierval = additionalmultiplierdoublespinboxes[i]->value();
				timeval = timespinboxes[i]->value();

				if (firsttimevalue == -1) {
					firsttimevalue = timeval;
				}
				else {
					if (firsttimevalue != timeval) {
						kineticsdata = true;
					}
				}

				if (groupname.empty()) {
					QMessageBox msgBox;
					QString errstr = "The group name in the row no. ";
					errstr += QVariant(i + 1).toString();
					errstr += " cannot be empty !";
					msgBox.setText(errstr);
					msgBox.exec();
					return false;
				}

				if (groupcolor.count(groupname) == 0) {
					groupcolor[groupname] = color;
				}
				else {
					if (groupcolor[groupname] != color) {
						QMessageBox msgBox;
						QString errstr = "The data files in the group ";
						errstr += groupname.c_str();
						errstr += " must have the same color !";
						msgBox.setText(errstr);
						msgBox.exec();
						return false;
					}
				}

				if (groupdilution.count(groupname) == 0) {
					groupdilution[groupname] = dilutionval;
				}
				else {
					if (fabs(groupdilution[groupname] - dilutionval) > 0.000001) {
						QMessageBox msgBox;
						QString errstr = "The data files in the group ";
						errstr += groupname.c_str();
						errstr += " must have the same dilution factor !";
						msgBox.setText(errstr);
						msgBox.exec();
						return false;
					}
				}

				if (groupadditionalmultiplier.count(groupname) == 0) {
					groupadditionalmultiplier[groupname] = additionalmultiplierval;
				}
				else {
					if (fabs(groupadditionalmultiplier[groupname] - additionalmultiplierval) > 0.000000001) {
						QMessageBox msgBox;
						QString errstr = "The data files in the group ";
						errstr += groupname.c_str();
						errstr += " must have the same additional multiplier value !";
						msgBox.setText(errstr);
						msgBox.exec();
						return false;
					}
				}

				if (grouptime.count(groupname) == 0) {
					grouptime[groupname] = timeval;
				}
				else {
					if (grouptime[groupname] != timeval) {
						QMessageBox msgBox;
						QString errstr = "The data files in the group ";
						errstr += groupname.c_str();
						errstr += " must have the same collection time value !";
						msgBox.setText(errstr);
						msgBox.exec();
						return false;
					}
				}

			}

			if (comboboxes[i]->currentIndex() == 1) {

				color = colorwidgets[i]->getColor();
				concentrationval = (long long)(concentrationdoublespinboxes[i]->value() * 1000.0);

				if (concentrationcolor.count(concentrationval) == 0) {
					concentrationcolor[concentrationval] = color;
				}
				else {
					if (concentrationcolor[concentrationval] != color) {
						QMessageBox msgBox;
						QString errstr = "The data files with the same concentration value ";
						errstr += QVariant(concentrationdoublespinboxes[i]->value()).toString();
						errstr += " must have the same color !";
						msgBox.setText(errstr);
						msgBox.exec();
						return false;
					}
				}

			}

		}

	}

	if (kineticsdata) {
		map<string, string> colortime;

		size = (int)checkboxes.size();
		for (int i = 0; i < size; i++) {

			if (checkboxes[i]->isChecked()) {

				if (comboboxes[i]->currentIndex() == 0) {

					color = colorwidgets[i]->getColor();
					groupname = groupnames[i]->text().toStdString();
					timeval = timespinboxes[i]->value();

					string ct = color.name().toStdString();
					ct += "@";
					ct += to_string(timeval);

					if (colortime.count(ct) == 0) {
						colortime[ct] = groupname;
					}
					else {
						if (colortime[ct].compare(groupname) != 0) {
							QMessageBox msgBox;
							QString errstr = "The groups ";
							errstr += groupname.c_str();
							errstr += " and ";
							errstr += colortime[ct].c_str();
							errstr += " must have different colors because the sample collection time is equal !";
							msgBox.setText(errstr);
							msgBox.exec();
							return false;
						}
					}

				}
			}
		}
	}

	allzeros = true;

	size = (int)compoundslist->count();
	for (int i = 0; i < size; i++) {
		if (compoundslist->item(i)->isSelected()) {
			allzeros = false;
			break;
		}
	}

	if (allzeros) {
		QMessageBox msgBox;
		QString errstr = "At least one ion type must be selected !";
		msgBox.setText(errstr);
		msgBox.exec();
		return false;
	}

	internalusedvector.clear();
	internalcolorsvector.clear();
	internalfilenames.clear();
	internaldatatypesvector.clear();
	internalgroupsvector.clear();
	internalconcentrationsvector.clear();
	internaldilutionsvector.clear();
	internaladditionalmultipliersvector.clear();
	internaltimesvector.clear();

	size = (int)lineedits.size();
	for (int i = 0; i < size; i++) {
		internalusedvector.push_back(checkboxes[i]->isChecked());
		internalcolorsvector.push_back(colorwidgets[i]->getColor());
		internalfilenames.push_back(lineedits[i]->text().toStdString());
		internaldatatypesvector.push_back(comboboxes[i]->currentIndex());
		internalgroupsvector.push_back(groupnames[i]->text().toStdString());
		internalconcentrationsvector.push_back(concentrationdoublespinboxes[i]->value());
		internaldilutionsvector.push_back(dilutiondoublespinboxes[i]->value());
		internaladditionalmultipliersvector.push_back(additionalmultiplierdoublespinboxes[i]->value());
		internaltimesvector.push_back(timespinboxes[i]->value());
	}

	internalcompounds.clear();
	internalselectedionsvector.clear();

	size = (int)compoundslist->count();
	for (int i = 0; i < size; i++) {
		internalcompounds.push_back(compoundslist->item(i)->text().toStdString());
		internalselectedionsvector.push_back(compoundslist->item(i)->isSelected());
	}

	internalequationtype = equationcombobox->currentIndex();
	internala = doublespinboxa->value();
	internalb = doublespinboxb->value();
	internaleictype = eiccombobox->currentIndex();
	internalpeakshape = peakshapecombobox->currentIndex();
	for (size_t i = 0; i < internalstandards.size(); i++) {
		internalstandards[i] = standardcomboboxes[i]->currentIndex();
	}
	internalforcevalue = forcevaluecombobox->currentIndex();
	internalreplicates = replicatescombobox->currentIndex();

	emit calibrationRedefined();

	return true;
}


void cDefineCalibrationWidget::okButtonReleased() {
	if (applyButtonReleased()) {
		hide();
	}
}


void cDefineCalibrationWidget::cancelButtonReleased() {
	int size = (int)internalfilenames.size();
	for (int i = 0; i < size; i++) {
		checkboxes[i]->setChecked(internalusedvector[i]);
		colorwidgets[i]->setColor(internalcolorsvector[i]);
		lineedits[i]->setText(internalfilenames[i].c_str());
		comboboxes[i]->setCurrentIndex(internaldatatypesvector[i]);
		groupnames[i]->setText(internalgroupsvector[i].c_str());
		concentrationdoublespinboxes[i]->setValue(internalconcentrationsvector[i]);
		dilutiondoublespinboxes[i]->setValue(internaldilutionsvector[i]);
		additionalmultiplierdoublespinboxes[i]->setValue(internaladditionalmultipliersvector[i]);
		timespinboxes[i]->setValue(internaltimesvector[i]);
	}

	compoundslist->clear();

	size = (int)internalcompounds.size();
	for (int i = 0; i < size; i++) {
		compoundslist->addItem(internalcompounds[i].c_str());
		compoundslist->item(i)->setSelected(internalselectedionsvector[i]);
	}

	equationcombobox->setCurrentIndex(internalequationtype);
	doublespinboxa->setValue(internala);
	doublespinboxb->setValue(internalb);
	eiccombobox->setCurrentIndex(internaleictype);
	peakshapecombobox->setCurrentIndex(internalpeakshape);
	for (size_t i = 0; i < internalstandards.size(); i++) {
		standardcomboboxes[i]->setCurrentIndex(internalstandards[i]);
	}
	forcevaluecombobox->setCurrentIndex(internalforcevalue);
	replicatescombobox->setCurrentIndex(internalreplicates);

	hide();
}


void cDefineCalibrationWidget::clearIonsButtonReleased() {
	int size = compoundslist->count();
	for (int i = 0; i < size; i++) {
		compoundslist->item(i)->setSelected(false);
	}
}


bool cDefineCalibrationWidget::selectPreviousIonButtonReleased() {
	int size = compoundslist->count();

	if (size == 0) {
		return false;
	}

	int selected = 0;
	int pos = -1;
	for (int i = 0; i < size; i++) {
		if (compoundslist->item(i)->isSelected()) {
			if (selected == 0) {
				pos = i;
			}
			selected++;
		}
	}

	if (selected > 1) {
		QMessageBox msgBox;
		QString errstr = "More than one ion type is selected !";
		msgBox.setText(errstr);
		msgBox.exec();
		return false;
	}

	if (selected == 0) {
		compoundslist->item(size - 1)->setSelected(true);
		compoundslist->scrollToItem(compoundslist->item(size - 1));
	}

	if ((selected == 1) && (pos > 0)) {
		compoundslist->item(pos)->setSelected(false);
		compoundslist->item(pos - 1)->setSelected(true);
		compoundslist->scrollToItem(compoundslist->item(pos - 1));
	}

	return applyButtonReleased();
}


bool cDefineCalibrationWidget::selectNextIonButtonReleased() {
	int size = compoundslist->count();

	if (size == 0) {
		return false;
	}

	int selected = 0;
	int pos = -1;
	for (int i = 0; i < size; i++) {
		if (compoundslist->item(i)->isSelected()) {
			if (selected == 0) {
				pos = i;
			}
			selected++;
		}
	}

	if (selected > 1) {
		QMessageBox msgBox;
		QString errstr = "More than one ion type is selected !";
		msgBox.setText(errstr);
		msgBox.exec();
		return false;
	}

	if (selected == 0) {
		compoundslist->item(0)->setSelected(true);
		compoundslist->scrollToItem(compoundslist->item(0));
	}

	if ((selected == 1) && (pos + 1 < size)) {
		compoundslist->item(pos)->setSelected(false);
		compoundslist->item(pos + 1)->setSelected(true);
		compoundslist->scrollToItem(compoundslist->item(pos + 1));
	}

	return applyButtonReleased();
}


void cDefineCalibrationWidget::loadMetadata() {
	QString filename = QFileDialog::getOpenFileName(this, tr("Load Metadata..."), lastdirmetadatafile, tr("Quantification Metadata File (*.quantification)"));

	if (filename.isEmpty()) {
		return;
	}

	lastdirmetadatafile = filename;
	layersfileloaded = true;

	QString shortname;
	if (lastdirmetadatafile.toStdString().rfind('/') != string::npos) {
		shortname = lastdirmetadatafile.toStdString().substr(lastdirmetadatafile.toStdString().rfind('/') + 1).c_str();
	}
	if (!shortname.isEmpty()) {
		setWindowTitle(editorname + QString(" - ") + shortname);
	}
	else {
		setWindowTitle(editorname);
	}

	QString qloadstring, qlayername, qdatafilename, loaded;
	QSettings settings(lastdirmetadatafile, QSettings::IniFormat);

	bool found;
	int size;
	int cnt;

	// load files metadata

	size = (int)internalfilenames.size();
	for (int i = 0; i < size; i++) {
		((QCheckBox *)gridlayout->itemAtPosition(i + 1, 0)->widget())->setChecked(false);
		((cColorWidget *)gridlayout->itemAtPosition(i + 1, 1)->widget())->setColor(QColor(0, 0, 255));
		((QComboBox *)gridlayout->itemAtPosition(i + 1, 12)->widget())->setCurrentIndex(0);
		((QLineEdit *)gridlayout->itemAtPosition(i + 1, 14)->widget())->setText("0");
		((QDoubleSpinBox *)gridlayout->itemAtPosition(i + 1, 24)->widget())->setValue(0);
		((QDoubleSpinBox *)gridlayout->itemAtPosition(i + 1, 25)->widget())->setValue(1);
		((QSpinBox *)gridlayout->itemAtPosition(i + 1, 26)->widget())->setValue(0);
	}

	qloadstring = "datafile_info_count";
	cnt = settings.value(qloadstring, 0).toInt();

	for (int i = 0; i < cnt; i++) {
		qdatafilename = "datafile_info_" + QVariant(i).toString() + "_";

		qloadstring = qdatafilename + "filename";
		loaded = settings.value(qloadstring, "").toString();
		found = false;

		for (int j = 0; j < size; j++) {
			if (((QLineEdit *)gridlayout->itemAtPosition(j + 1, 2)->widget())->text().toStdString().compare(loaded.toStdString()) == 0) {

				qloadstring = qdatafilename + "use";
				((QCheckBox *)gridlayout->itemAtPosition(j + 1, 0)->widget())->setChecked(settings.value(qloadstring, false).toBool());

				qloadstring = qdatafilename + "color";
				QColor tmpcolor;
				tmpcolor.setNamedColor(settings.value(qloadstring, "#0000ff").toString());
				((cColorWidget *)gridlayout->itemAtPosition(j + 1, 1)->widget())->setColor(tmpcolor);

				qloadstring = qdatafilename + "type";
				((QComboBox *)gridlayout->itemAtPosition(j + 1, 12)->widget())->setCurrentIndex(settings.value(qloadstring, 0).toInt());

				qloadstring = qdatafilename + "groupname";
				((QLineEdit *)gridlayout->itemAtPosition(j + 1, 14)->widget())->setText(settings.value(qloadstring, "0").toString());

				qloadstring = qdatafilename + "concentration";
				((QDoubleSpinBox *)gridlayout->itemAtPosition(j + 1, 24)->widget())->setValue(settings.value(qloadstring, 0).toDouble());

				qloadstring = qdatafilename + "dilution";
				((QDoubleSpinBox *)gridlayout->itemAtPosition(j + 1, 25)->widget())->setValue(settings.value(qloadstring, 1).toDouble());

				qloadstring = qdatafilename + "additionalmultiplier";
				((QDoubleSpinBox *)gridlayout->itemAtPosition(j + 1, 26)->widget())->setValue(settings.value(qloadstring, 1).toDouble());

				qloadstring = qdatafilename + "samplecollectiontime";
				((QSpinBox *)gridlayout->itemAtPosition(j + 1, 27)->widget())->setValue(settings.value(qloadstring, 0).toInt());

				found = true;
				break;
			}
		}

		if (!found) {
			cout << "The file was not found: " << loaded.toStdString() << endl;
		}
	}

	// load ion types

	size = compoundslist->count();
	for (int i = 0; i < size; i++) {
		compoundslist->item(i)->setSelected(false);
	}

	qloadstring = "compound_count";
	cnt = settings.value(qloadstring, 0).toInt();
	
	for (int i = 0; i < cnt; i++) {
		qloadstring = "compound_" + QVariant(i).toString();
		loaded = settings.value(qloadstring, "").toString();
		found = false;

		for (int j = 0; j < size; j++) {
			if (compoundslist->item(j)->text().toStdString().compare(loaded.toStdString()) == 0) {
				compoundslist->item(j)->setSelected(true);
				found = true;
				break;
			}
		}

		if (!found) {
			cout << "The following ion type could not be selected: " << loaded.toStdString() << endl;
		}
	}

	// load other parameters

	qloadstring = "equation_mode";
	equationcombobox->setCurrentIndex(settings.value(qloadstring, 0).toInt());

	qloadstring = "value_a";
	doublespinboxa->setValue(settings.value(qloadstring, 1).toDouble());

	qloadstring = "value_b";
	doublespinboxb->setValue(settings.value(qloadstring, 0).toDouble());

	qloadstring = "eic_mode";
	eiccombobox->setCurrentIndex(settings.value(qloadstring, 0).toInt());

	qloadstring = "peak_shape";
	peakshapecombobox->setCurrentIndex(settings.value(qloadstring, 0).toInt());

	for (int i = 0; i < (int)standardcomboboxes.size(); i++) {
		qloadstring = "standard_" + QVariant(i).toString();

		loaded = settings.value(qloadstring, "").toString();
		if (standardcomboboxes[i]->count() > 0) {
			standardcomboboxes[i]->setCurrentIndex(0);
		}

		for (int j = 0; j < standardcomboboxes[i]->count(); j++) {
			if (standardcomboboxes[i]->itemText(j).toStdString().compare(loaded.toStdString()) == 0) {
				standardcomboboxes[i]->setCurrentIndex(j);
				break;
			}
		}
	}

	qloadstring = "force_value";
	forcevaluecombobox->setCurrentIndex(settings.value(qloadstring, 0).toInt());

	qloadstring = "technical_replicates";
	replicatescombobox->setCurrentIndex(settings.value(qloadstring, 0).toInt());
}


void cDefineCalibrationWidget::saveMetadata() {
	if (!layersfileloaded || saveascalled) {
		QString filename = QFileDialog::getSaveFileName(this, tr("Save Metadata As..."), lastdirmetadatafile, tr("Quantification Metadata File (*.quantification)"));
		if (filename.isEmpty()) {
			saveascalled = false;
			return;
		}
		lastdirmetadatafile = filename;
	}

	if (layersfileloaded && !saveascalled) {
		QMessageBox::StandardButton reply;
		reply = QMessageBox::question(this, editorname, "Save changes ?", QMessageBox::Yes | QMessageBox::No);
		if (reply == QMessageBox::No) {
			return;
		}
	}

	layersfileloaded = true;
	saveascalled = false;

	QString shortname;
	if (lastdirmetadatafile.toStdString().rfind('/') != string::npos) {
		shortname = lastdirmetadatafile.toStdString().substr(lastdirmetadatafile.toStdString().rfind('/') + 1).c_str();
	}
	if (!shortname.isEmpty()) {
		setWindowTitle(editorname + QString(" - ") + shortname);
	}
	else {
		setWindowTitle(editorname);
	}

	QString qsavestring, qdatafilename;
	QSettings settings(lastdirmetadatafile, QSettings::IniFormat);
	settings.clear();

	int size = (int)internalfilenames.size();
	settings.setValue("datafile_info_count", size);

	for (int i = 0; i < size; i++) {
		qdatafilename = "datafile_info_" + QVariant(i).toString() + "_";

		qsavestring = qdatafilename + "use";
		((QCheckBox *)gridlayout->itemAtPosition(i + 1, 0)->widget())->isChecked() ? settings.setValue(qsavestring, 1) : settings.setValue(qsavestring, 0);

		qsavestring = qdatafilename + "color";
		settings.setValue(qsavestring, ((cColorWidget *)gridlayout->itemAtPosition(i + 1, 1)->widget())->getColor().name());

		qsavestring = qdatafilename + "filename";
		settings.setValue(qsavestring, ((QLineEdit *)gridlayout->itemAtPosition(i + 1, 2)->widget())->text());

		qsavestring = qdatafilename + "type";
		settings.setValue(qsavestring, ((QComboBox *)gridlayout->itemAtPosition(i + 1, 12)->widget())->currentIndex());

		qsavestring = qdatafilename + "groupname";
		settings.setValue(qsavestring, ((QLineEdit *)gridlayout->itemAtPosition(i + 1, 14)->widget())->text());

		qsavestring = qdatafilename + "concentration";
		settings.setValue(qsavestring, ((QDoubleSpinBox *)gridlayout->itemAtPosition(i + 1, 24)->widget())->value());

		qsavestring = qdatafilename + "dilution";
		settings.setValue(qsavestring, ((QDoubleSpinBox *)gridlayout->itemAtPosition(i + 1, 25)->widget())->value());

		qsavestring = qdatafilename + "additionalmultiplier";
		settings.setValue(qsavestring, ((QDoubleSpinBox *)gridlayout->itemAtPosition(i + 1, 26)->widget())->value());

		qsavestring = qdatafilename + "samplecollectiontime";
		settings.setValue(qsavestring, ((QSpinBox *)gridlayout->itemAtPosition(i + 1, 27)->widget())->value());
	}

	int reducedsize = 0;
	size = compoundslist->count();

	for (int i = 0; i < size; i++) {
		if (compoundslist->item(i)->isSelected()) {
			qsavestring = "compound_" + QVariant(reducedsize).toString();
			settings.setValue(qsavestring, compoundslist->item(i)->text());
			reducedsize++;
		}
	}

	settings.setValue("compound_count", reducedsize);

	qsavestring = "equation_mode";
	settings.setValue(qsavestring, equationcombobox->currentIndex());

	qsavestring = "value_a";
	settings.setValue(qsavestring, doublespinboxa->value());

	qsavestring = "value_b";
	settings.setValue(qsavestring, doublespinboxb->value());

	qsavestring = "eic_mode";
	settings.setValue(qsavestring, eiccombobox->currentIndex());

	qsavestring = "peak_shape";
	settings.setValue(qsavestring, peakshapecombobox->currentIndex());

	for (int i = 0; i < (int)standardcomboboxes.size(); i++) {
		qsavestring = "standard_" + QVariant(i).toString();
		settings.setValue(qsavestring, standardcomboboxes[i]->currentText());
	}

	qsavestring = "force_value";
	settings.setValue(qsavestring, forcevaluecombobox->currentIndex());

	qsavestring = "technical_replicates";
	settings.setValue(qsavestring, replicatescombobox->currentIndex());
}


void cDefineCalibrationWidget::saveMetadataAs() {
	saveascalled = true;
	saveMetadata();
}


void cDefineCalibrationWidget::dataTypeChanged(int index) {
	QComboBox* combobox = qobject_cast<QComboBox*>(sender());
	int position = gridlayout->indexOf(combobox);

	int row, column, rowspan, colspan;
	gridlayout->getItemPosition(position, &row, &column, &rowspan, &colspan);

	row--;

	if (row < 0) {
		return;
	}

	if (index == 0) {
		groupnames[row]->setDisabled(false);
		//colorwidgets[row]->setDisabled(false);
		concentrationdoublespinboxes[row]->setDisabled(true);
		dilutiondoublespinboxes[row]->setDisabled(false);
		additionalmultiplierdoublespinboxes[row]->setDisabled(false);
		timespinboxes[row]->setDisabled(false);
	}

	if (index == 1) {
		groupnames[row]->setDisabled(true);
		//colorwidgets[row]->setDisabled(true);
		concentrationdoublespinboxes[row]->setDisabled(false);
		dilutiondoublespinboxes[row]->setDisabled(true);
		additionalmultiplierdoublespinboxes[row]->setDisabled(true);
		timespinboxes[row]->setDisabled(true);
	}
}


void cDefineCalibrationWidget::equationChanged(int index) {
	if (index == 2) {
		doublespinboxa->setEnabled(true);
		doublespinboxb->setEnabled(true);
	}
	else {
		doublespinboxa->setEnabled(false);
		doublespinboxb->setEnabled(false);
	}
}

