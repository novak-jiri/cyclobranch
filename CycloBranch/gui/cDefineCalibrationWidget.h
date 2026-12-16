/**
	\file cDefineCalibrationWidget.h
	\brief The widget for definition of calibration curve.
*/


#ifndef _CDEFINECALIBRATIONWIDGET_H
#define _CDEFINECALIBRATIONWIDGET_H

#include <QWidget>
#include <QDesktopServices>
#include <QUrl>
#include <QFileInfo>

#include "core/utilities.h"


// forward declaration
class QScrollArea;
class QVBoxLayout;
class QHBoxLayout; 
class QGridLayout;
class QLabel;
class QListWidget;
class QCheckBox;
class QLineEdit;
class QSpinBox;
class QDoubleSpinBox;
class QPushButton;
class QComboBox;
class QFormLayout;


/**
	\brief Select a color corresponding to a group.
*/
class cColorWidget : public QWidget {

	Q_OBJECT

public:

	/**
		\brief The constructor.
		\param defaultcolor default color of the button
		\param lastusedcolor a color last selected by a user
	*/
	cColorWidget(QColor defaultcolor, QColor* lastusedcolor);


	/**
		\brief Get the color.
		\retval QColor color
	*/
	QColor getColor();


	/**
		\brief Set the color.
		\param color color
	*/
	void setColor(QColor color);


	/**
		\brief The destructor.
	*/
	~cColorWidget();


protected:


	/**
		\brief Handle the mouse release event.
		\param event pointer to QMouseEvent
	*/
	void mouseReleaseEvent(QMouseEvent *event);


private:

	QPushButton* colorButton;
	QVBoxLayout* vlayout;
	QColor currentcolor;
	QColor* lastusedcolor;


private slots:

	void openDialog();

};


/**
	\brief The widget for definition of calibration curve.
*/
class cDefineCalibrationWidget : public QWidget
{
	Q_OBJECT

public:


	/**
		\brief The constructor.
	*/ 
	cDefineCalibrationWidget();


	/**
		\brief The destructor.
	*/ 
	~cDefineCalibrationWidget();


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
		storeIntVector(internalusedvector, os);

		vector<string> colornames;
		for (auto it : internalcolorsvector) {
			colornames.push_back(it.name().toStdString());
		}
		storeStringVector(colornames, os);

		storeStringVector(internalfilenames, os);
		storeIntVector(internaldatatypesvector, os);
		storeStringVector(internalgroupsvector, os);
		storeDoubleVector(internalconcentrationsvector, os);
		storeDoubleVector(internaldilutionsvector, os);
		storeDoubleVector(internaladditionalmultipliersvector, os);
		storeIntVector(internaltimesvector, os);

		storeStringVector(internalcompounds, os);
		storeIntVector(internalselectedionsvector, os);

		os.write((char *)&internalequationtype, sizeof(int));
		os.write((char *)&internaleictype, sizeof(int));
		os.write((char *)&internalpeakshape, sizeof(int));

		storeIntVector(internalstandards, os);

		os.write((char*)&internalforcevalue, sizeof(int));
		os.write((char*)&internalreplicates, sizeof(int));

		os.write((char *)&internala, sizeof(double));
		os.write((char *)&internalb, sizeof(double));
	}


	/**
		\brief Load the content from an input stream.
		\param is an input stream
		\param fileversionpart1 first number of .res the file version
		\param fileversionpart2 second number of .res the file version
		\param fileversionpart3 third number of .res the file version
	*/ 
	template <typename TIFStream> void load(TIFStream& is, int fileversionpart1, int fileversionpart2, int fileversionpart3) {
		loadIntVector(internalusedvector, is);

		vector<string> colornames;
		internalcolorsvector.clear();
		if (isCompatibleVersion(fileversionpart1, fileversionpart2, fileversionpart3, 2, 1, 71)) {
			loadStringVector(colornames, is);
			for (auto it : colornames) {
				QColor tmpcolor;
				tmpcolor.setNamedColor(it.c_str());
				internalcolorsvector.push_back(tmpcolor);
			}
		}
		else {
			internalcolorsvector.resize(internalusedvector.size(), QColor(0, 0, 255));
		}

		loadStringVector(internalfilenames, is);

		if (isCompatibleVersion(fileversionpart1, fileversionpart2, fileversionpart3, 2, 1, 18)) {
			loadIntVector(internaldatatypesvector, is);

			if (isCompatibleVersion(fileversionpart1, fileversionpart2, fileversionpart3, 2, 1, 27)) {
				loadStringVector(internalgroupsvector, is);
			}
			else {
				vector<int> tmpgroupsvector;
				loadIntVector(tmpgroupsvector, is);

				internalgroupsvector.clear();
				for (auto it : tmpgroupsvector) {
					internalgroupsvector.push_back(to_string(it));
				}
			}
		}
		else {
			internaldatatypesvector.clear();
			internaldatatypesvector.resize(internalusedvector.size(), 0);

			internalgroupsvector.clear();
			internalgroupsvector.resize(internalusedvector.size());

			for (int i = 0; i < (int)internalgroupsvector.size(); i++) {
				internalgroupsvector[i] = i + 1;
			}
		}

		loadDoubleVector(internalconcentrationsvector, is);

		if (isCompatibleVersion(fileversionpart1, fileversionpart2, fileversionpart3, 2, 1, 67)) {
			loadDoubleVector(internaldilutionsvector, is);
		}
		else {
			internaldilutionsvector.clear();
			internaldilutionsvector.resize(internalusedvector.size(), 1);
		}

		if (isCompatibleVersion(fileversionpart1, fileversionpart2, fileversionpart3, 2, 1, 130)) {
			loadDoubleVector(internaladditionalmultipliersvector, is);
		}
		else {
			internaladditionalmultipliersvector.clear();
			internaladditionalmultipliersvector.resize(internalusedvector.size(), 1);
		}

		if (isCompatibleVersion(fileversionpart1, fileversionpart2, fileversionpart3, 2, 1, 25)) {
			loadIntVector(internaltimesvector, is);
		}
		else {
			internaltimesvector.clear();
			internaltimesvector.resize(internalusedvector.size(), 0);
		}

		loadStringVector(internalcompounds, is);
		loadIntVector(internalselectedionsvector, is);

		if (isCompatibleVersion(fileversionpart1, fileversionpart2, fileversionpart3, 2, 1, 16)) {
			is.read((char *)&internalequationtype, sizeof(int));
			is.read((char *)&internaleictype, sizeof(int));
			is.read((char *)&internalpeakshape, sizeof(int));

			if (isCompatibleVersion(fileversionpart1, fileversionpart2, fileversionpart3, 2, 1, 90)) {
				loadIntVector(internalstandards, is);
			}
			else {
				is.read((char*)&internalstandards[0], sizeof(int));
			}
		}
		else {
			internalequationtype = 0;
			internaleictype = 0;
			internalpeakshape = 0;
			internalstandards[0] = 0;
		}

		if (isCompatibleVersion(fileversionpart1, fileversionpart2, fileversionpart3, 2, 1, 81)) {
			is.read((char *)&internalforcevalue, sizeof(int));
		}
		else {
			internalforcevalue = 0;
		}

		if (isCompatibleVersion(fileversionpart1, fileversionpart2, fileversionpart3, 2, 1, 109)) {
			is.read((char*)&internalreplicates, sizeof(int));
		}
		else {
			internalreplicates = 0;
		}

		if (isCompatibleVersion(fileversionpart1, fileversionpart2, fileversionpart3, 2, 1, 19)) {
			is.read((char *)&internala, sizeof(double));
			is.read((char *)&internalb, sizeof(double));
		}
		else {
			internala = 1;
			internalb = 0;
		}
	}


	/**
		\brief Prepare widget for visualization.
		\param filenames list of files
		\param compounds list of compounds
	*/
	void prepareWidget(vector<string>& filenames, vector<string>& compounds);


	/**
		\brief Get data from dialog.
		\param usedvector vector of used items
		\param colorsvector vector of colors
		\param datatypesvector vector of sample types
		\param groupsvector vector of groups of names of technical replicates
		\param concentrationsvector vector of concentrations
		\param dilutionsvector vector of dilution factors
		\param additionalmultipliersvector vector of additional multipliers
		\param timesvector vector of time values
		\param selectedionsvector vector of selected ions
		\param equationtype type of linear equation (y = a*x, y = a*x + b or manual mode)
		\param manuala the parameter 'a' in manual mode
		\param manualb the parameter 'b' in manual mode
		\param eictype type of EIC chromatogram (highest peaks = 0, all isotopes = 1)
		\param peakshape shape of chromatographic peak
		\param standards a vector of standards
		\param forcevalue select what to do if a peak shape does not fit (mark values as detected = 0; force values = 1)
		\param replicates select if the technical replicates are visualized separately or merged using sample collection time
	*/
	void getData(vector<int>& usedvector, vector<QColor>& colorsvector, vector<int>& datatypesvector, vector<string>& groupsvector, vector<double>& concentrationsvector, vector<double>& dilutionsvector, vector<double>& additionalmultipliersvector, vector<int>& timesvector, vector<int>& selectedionsvector, int& equationtype, double& manuala, double& manualb, int& eictype, int& peakshape, vector<int>& standards, int& forcevalue, int& replicates);


	/**
		\brief Show metabolic curve
		\param item item to be shown
	*/
	void showMetabolicCurve(int item);



private:

	QScrollArea* scrollarea;
	QWidget* scrollwidget;
	QVBoxLayout* scrolllayout;

	QVBoxLayout* vlayout;
	QWidget* filelistwidget;

	QGridLayout* gridlayout;

	QLabel* uselabel;
	QLabel* colorlabel;
	QLabel* filelabel;
	QLabel* grouplabel;
	QLabel* datatypelabel;
	QLabel* concentrationlabel;
	QLabel* dilutionlabel;
	QLabel* additionalmultiplierlabel;
	QLabel* timelabel;

	vector<QCheckBox*> checkboxes;
	vector<cColorWidget*> colorwidgets;
	vector<QLineEdit*> lineedits;
	vector<QComboBox*> comboboxes;
	vector<QLineEdit*> groupnames;
	vector<QDoubleSpinBox*> concentrationdoublespinboxes;
	vector<QDoubleSpinBox*> dilutiondoublespinboxes;
	vector<QDoubleSpinBox*> additionalmultiplierdoublespinboxes;
	vector<QSpinBox*> timespinboxes;

	QLabel* compoundslabel;
	QListWidget* compoundslist;
	QVBoxLayout* compoundslayout;
	QWidget* compoundswidget;

	QFormLayout* formlayout;
	QWidget* formwidget;

	QComboBox* equationcombobox;
	QDoubleSpinBox* doublespinboxa;
	QDoubleSpinBox* doublespinboxb;
	QComboBox* eiccombobox;
	QComboBox* peakshapecombobox;
	vector<QComboBox*> standardcomboboxes;
	QComboBox* forcevaluecombobox;
	QComboBox* replicatescombobox;

	QPushButton* clearionsbutton;
	QPushButton* selectpreviousionbutton;
	QPushButton* selectnextionbutton;
	QPushButton* okbutton;
	QPushButton* cancelbutton;
	QPushButton* applybutton;
	QPushButton* loadmetadatabutton;
	QPushButton* savemetadatabutton;
	QPushButton* savemetadataasbutton;
	QHBoxLayout* buttonslayout;
	QWidget* buttonswidget;

	vector<int> internalusedvector;
	vector<QColor> internalcolorsvector;
	vector<string> internalfilenames;
	vector<int> internaldatatypesvector;
	vector<string> internalgroupsvector;
	vector<double> internalconcentrationsvector;
	vector<double> internaldilutionsvector;
	vector<double> internaladditionalmultipliersvector;
	vector<int> internaltimesvector;

	vector<string> internalcompounds;
	vector<int> internalselectedionsvector;

	int internalequationtype;
	double internala;
	double internalb;
	int internaleictype;
	int internalpeakshape;
	vector<int> internalstandards;
	int internalforcevalue;
	int internalreplicates;

	QString editorname;
	QString lastdirmetadatafile;

	bool layersfileloaded;
	bool saveascalled;

	QColor lastusedcolor;

protected:


	/**
		\brief Handle a key press event.
		\param event pointer to QKeyEvent
	*/ 
	void keyPressEvent(QKeyEvent *event);


private slots:


	void closeWindow();


	void okButtonReleased();


	void cancelButtonReleased();


	bool applyButtonReleased();


	void clearIonsButtonReleased();


	bool selectPreviousIonButtonReleased();


	bool selectNextIonButtonReleased();
	

	void loadMetadata();


	void saveMetadata();


	void saveMetadataAs();


	void dataTypeChanged(int index);

	
	void equationChanged(int index);


signals:


	/**
		\brief Parameters of calibration curve were redefined.
	*/
	void calibrationRedefined();

};

#endif

