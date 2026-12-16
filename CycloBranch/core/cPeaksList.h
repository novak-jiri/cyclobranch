/**
	\file cPeaksList.h
	\brief The representation of a peak list.
*/


#ifndef _CPEAKSLIST_H
#define _CPEAKSLIST_H

#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <algorithm>

#include "core/cPeak.h"
#include "core/cMzML.h"
#include "core/cImzML.h"


using namespace std;


class cMainThread;


/**
	\brief Compare two peaks by relative intensities.
	\param a first peak
	\param b second peak
	\retval bool true when the relative intensity of the peak \a a is bigger than the relative intensity of the peak \a b
*/
bool compareRelativePeakIntensitiesDesc(const cPeak& a, const cPeak& b);


/**
	\brief Check whether two masses are inside a ppm mass error tolerance.
	\param experimentalmass first mass
	\param theoreticalmass second mass
	\param tolerance fragment mass error tolerance
	\retval bool true when masses are inside a mass tolerance
*/
bool isInPpmMassErrorTolerance(double experimentalmass, double theoreticalmass, double tolerance);


/**
	\brief Compute a ppm error between two masses.
	\param experimentalmass first mass
	\param theoreticalmass second mass
	\retval double ppm error
*/
double ppmError(double experimentalmass, double theoreticalmass);


/**
	\brief Check if an m/z ratio exists in an experimental spectrum.
	\param mzratio theoretical m/z ratio
	\param experimentalpeaks an input experimental spectrum (sorted in ascending order)
	\param fragmentmasserrortolerance m/z error tolerance
	\retval true if the theoretical m/z ratio was mathed; false otherwise
*/
bool searchHint(double mzratio, cPeaksList& experimentalpeaks, double fragmentmasserrortolerance);


/**
	\brief The class representing a peak list.
*/
class cPeaksList {

	vector<cPeak> peaks;

	double rt;

	int rtunit;

	int x, y;

	string title;

public:


	/**
		\brief The constructor.
	*/ 
	cPeaksList();


	/**
		\brief The copy constructor.
		\param peakslist reference to a cPeaksList
	*/ 
	cPeaksList(const cPeaksList& peakslist);


	/**
		\brief Overloaded operator=.
		\param peakslist reference to a cPeaksList
	*/ 
	cPeaksList& operator=(const cPeaksList& peakslist);


	/**
		\brief Clear the peak list.
	*/ 
	void clear();


	/**
		\brief Attach a peak list.
		\param peaklist peaklist which will be attached
	*/ 
	void attach(cPeaksList& peaklist);


	/**
		\brief Add a peak.
		\param peak peak which will be added
	*/ 
	void add(cPeak& peak);


	/**
		\brief Load the spectrum from a plain text stream (tab separated values m/z ratio and intensity).
		\param stream source stream
	*/ 
	void loadFromPlainTextStream(ifstream &stream);


	/**
		\brief Load the spectrum from a .csv file converted from a .baf file by CompassXport.
		\param stream source stream
	*/ 
	void loadFromBAFStream(ifstream &stream);


	/**
		\brief Load the spectrum from .ibd file.
		\param imzmlitem cImzML containing the offset in the ibd file
		\param ibdstream an input binary file stream
		\param use_64bit_float_mz_precision if true, 64bit mz precision is used; if false, 32bit precision is used
		\param use_64bit_float_intensity_precision if true, 64bit intensity precision is used; if false, 32bit precision is used
*/
	void loadFromIBDStream(cImzMLItem& imzmlitem, ifstream &ibdstream, bool use_64bit_float_mz_precision, bool use_64bit_float_intensity_precision);


	/**
		\brief Store the spectrum into .ibd file.
		\param ibdstream an output binary file stream
		\param use_64bit_float_mz_precision if true, 64bit mz precision is used; if false, 32bit precision is used
		\param use_64bit_float_intensity_precision if true, 64bit intensity precision is used; if false, 32bit precision is used
	*/
	void storeToIBDStream(ofstream &ibdstream, bool use_64bit_float_mz_precision, bool use_64bit_float_intensity_precision);


	/**
		\brief Load the spectrum from a .mgf file.
		\param stream source stream
		\param timeunit rt unit
	*/
	void loadFromMGFStream(ifstream &stream, int timeunit);


	/**
		\brief The number of peaks.
		\retval int number of peaks
	*/ 
	int size();


	/**
		\brief Print the spectrum.
		\param htmlterminatelines true if the html line endings should be used
		\param printgroupid true if the groupid should be printed
		\retval string string with a printed spectrum
	*/ 
	string print(bool htmlterminatelines = false, bool printgroupid = false);


	/**
		\brief Sort the peaks by mass.
		\param limit sort first \a limit peaks only; if \a limit == -1 then all peaks are sorted
	*/ 
	void sortbyMass(int limit = -1);


	/**
		\brief Sort the peaks by relative intensity in the descending order.
	*/ 
	void sortbyRelativeIntensityDesc();


	/**
		\brief Sort the peaks by absolute intensity in the descending order.
	*/ 
	void sortbyAbsoluteIntensityDesc();


	/**
		\brief Sort the peaks by group id.
	*/
	void sortbyGroupId();


	/**
		\brief Sort the peaks by order id.
	*/
	void sortbyOrderId();


	/**
		\brief Normalize intensities of peaks.
		\retval int 0 == success, -1 == maximum intensity <= 0
	*/ 
	int normalizeIntenzity();


	/**
		\brief Normalize intensities of peaks using a value.
		\param value normalization value
	*/
	void normalizeIntenzityByValue(double value);


	/**
		\brief Remove peaks with relative intensities lower than the threshold.
		\param minimumrelativeintensitythreshold minimum threshold of relative intensity
	*/
	void cropRelativeIntenzity(double minimumrelativeintensitythreshold);


	/**
		\brief Remove peaks with absolute intensities lower than the threshold.
		\param minimumabsoluteintensitythreshold minimum threshold of absolute intensity
	*/
	void cropAbsoluteIntenzity(unsigned minimumabsoluteintensitythreshold);


	/**
		\brief Crop mz ratio lower than a threshold.
		\param minimummz minimum threshold of mz ratio
		\param errortolerance mz error tolerance in ppm
	*/ 
	void cropMinimumMZRatio(double minimummz, double errortolerance);


	/**
		\brief Crop mz ratio bigger than a threshold.
		\param maximummz maximum threshold of mz ratio
		\param errortolerance mz error tolerance in ppm
	*/ 
	void cropMaximumMZRatio(double maximummz, double errortolerance);


	/**
		\brief Remove Gibbs peaks.
		\param minrelint minimum relative intensity of the most intense peak
		\param maxdistance maximum distance from the most intense peak
	*/
	void removeGibbsPeaks(double minrelint, double maxdistance);


	/**
		\brief Overloaded operator [].
		\param position position of a peak in the peak list
		\retval cPeak reference to the peak
	*/ 
	cPeak& operator[](int position);


	/**
		\brief Resize the peak list.
		\param size number of peaks
	*/ 
	void resize(int size);


	/**
		\brief Get the minimum mz ratio.
		\retval double minimum mz ratio
	*/ 
	double getMinimumMZRatio();


	/**
		\brief Get the maximum mz ratio.
		\retval double maximum mz ratio
	*/ 
	double getMaximumMZRatio();


	/**
		\brief Remove isotopic peaks.
		\param maximumcharge charge of the precursor
		\param fragmentmasserrortolerance mz error tolerance
		\param os reference to a main thread of the application (stream, respectively)
	*/ 
	void removeIsotopes(int maximumcharge, double fragmentmasserrortolerance, cMainThread* os = 0);


	/**
		\brief Get a position of a peak with specified mzratio.
		\param mzratio of searched peak
		\param fragmentmasserrortolerance mz error tolerance
		\retval int position; -1 when the peak is not found
	*/ 
	int find(double mzratio, double fragmentmasserrortolerance);


	/**
		\brief Remove a peak.
		\param position position of a peak
	*/ 
	void remove(int position);


	/**
		\brief Perform a deconvolution.
		\param maximumcharge charge of the precursor
		\param fragmentmasserrortolerance mz error tolerance
	*/ 
	void removeChargeVariants(int maximumcharge, double fragmentmasserrortolerance);


	/**
		\brief Remove neutral losses.
		\param loss mass change
		\param maximumcharge charge of the precursor
		\param fragmentmasserrortolerance mz error tolerance
	*/ 
	void removeNeutralLoss(double loss, int maximumcharge, double fragmentmasserrortolerance);


	/**
		\brief Remove peaks having set up the flag \a removeme == true.
	*/ 
	void removeObsolete();


	/**
		\brief Keep only n highest peaks in a window of a specified size.
		\param maximumnumberofpeaksinwindow maximum number of peaks in a window
		\param windowsize size of a window
	*/ 
	void maxHighestPeaksInWindow(int maximumnumberofpeaksinwindow, double windowsize);


	/**
		\brief Get the maximum relative intensity from an m/z interval.
		\param minmz minimum mz ratio
		\param maxmz maximum mz ratio
		\param hidematched true, if matched peaks are hidden
		\param hideunmatched true, if unmatched peaks are hidden
		\param peptidetype the type of peptide
		\param hidescrambled true, if scrambled peaks are hidden
		\retval double maximum relative intensity
	*/ 
	double getMaximumRelativeIntensityFromMZInterval(double minmz, double maxmz, bool hidematched, bool hideunmatched, ePeptideType peptidetype, bool hidescrambled);


	/**
		\brief Get the maximum absolute intensity from an m/z interval.
		\param minmz minimum mz ratio
		\param maxmz maximum mz ratio
		\param hidematched true, if matched peaks are hidden
		\param hideunmatched true, if unmatched peaks are hidden
		\param peptidetype the type of peptide
		\param hidescrambled true, if scrambled peaks are hidden
		\retval double maximum absolute intensity
	*/
	double getMaximumAbsoluteIntensityFromMZInterval(double minmz, double maxmz, bool hidematched, bool hideunmatched, ePeptideType peptidetype, bool hidescrambled);


	/**
		\brief Get the maximum relative intensity.
		\retval double maximum relative intensity
	*/
	double getMaximumRelativeIntensity();


	/**
		\brief Get the maximum absolute intensity.
		\retval double maximum absolute intensity
	*/
	double getMaximumAbsoluteIntensity();


	/**
		\brief Set the retention time.
		\param rt retention time
	*/
	void setRetentionTime(double rt);


	/**
		\brief Get the retention time.
		\retval double retention time
	*/
	double getRetentionTime();


	/**
		\brief Set the retention time unit.
		\param unit 0 == second, 1 == minute
	*/
	void setRetentionTimeUnit(int unit);


	/**
		\brief Get the retention time unit.
		\retval int 0 == second, 1 == minute
	*/
	int getRetentionTimeUnit();


	/**
		\brief Set the coordinates.
		\param x X coordinate
		\param y Y coordinate
	*/ 
	void setCoordinates(int x, int y);


	/**
		\brief Get the X coordinate.
		\retval int X coordinate
	*/ 
	int getCoordinateX();


	/**
		\brief Get the Y coordinate.
		\retval int Y coordinate
	*/ 
	int getCoordinateY();


	/**
		\brief Store the structure into an output stream.
		\param os an output stream
	*/ 
	template <typename TOFStream> void store(TOFStream& os) {
		int size;

		size = (int)peaks.size();
		os.write((char *)&size, sizeof(int));

		for (int i = 0; i < (int)peaks.size(); i++) {
			peaks[i].store(os);
		}

		os.write((char *)&rt, sizeof(double));

		os.write((char *)&rtunit, sizeof(int));

		os.write((char *)&x, sizeof(int));
		os.write((char *)&y, sizeof(int));

		storeString(title, os);
	}


	/**
		\brief Load the structure from an input stream.
		\param is an input stream
		\param fileversionpart1 first number of .res the file version
		\param fileversionpart2 second number of .res the file version
		\param fileversionpart3 third number of .res the file version
	*/ 
	template <typename TIFStream> void load(TIFStream& is, int fileversionpart1, int fileversionpart2, int fileversionpart3) {
		int size;

		is.read((char *)&size, sizeof(int));
		peaks.resize(size);

		for (int i = 0; i < (int)peaks.size(); i++) {
			peaks[i].load(is);
		}

		is.read((char *)&rt, sizeof(double));

		if (isCompatibleVersion(fileversionpart1, fileversionpart2, fileversionpart3, 2, 1, 12)) {
			is.read((char *)&rtunit, sizeof(int));
		}
		else {
			rtunit = 1;
		}

		is.read((char *)&x, sizeof(int));
		is.read((char *)&y, sizeof(int));

		loadString(title, is);
	}


	/**
		\brief Get the title.
		\retval string title
	*/ 
	string& getTitle();


	/**
		\brief Set the title.
		\param title title
	*/ 
	void setTitle(string& title);


	/**
		\brief Reduce redundant descriptions of peaks.
		\param peakdesctoid map of peak descriptions to ids
	*/
	void reducePeakDescriptions(unordered_map<string, int>& peakdesctoid);


	/**
		\brief Reduce redundant descriptions of isotope formulas.
		\param isotopeformuladesctoid map of isotope formula descriptions to ids
	*/
	void reduceIsotopeFormulaDescriptions(unordered_map<string, int>& isotopeformuladesctoid);


	/**
		\brief Define order ids of peaks.
	*/
	void fillOrderIDs();


	/**
		\brief Set isotope flags.
		\param value flag value
	*/
	void setIsotopeFlags(bool value);


	/**
		\brief Mark isotopic peaks in isotopic patterns.
	*/
	void markIsotopes();


	/**
		\brief Check if the object equals to another object.
		\param secondpeaklist object for comparison
		\retval bool true if the objects are equals
	*/
	bool equals(cPeaksList& secondpeaklist);

};


/**
	\brief Register cPeaksList by Qt.
*/
Q_DECLARE_METATYPE(cPeaksList);

#endif
