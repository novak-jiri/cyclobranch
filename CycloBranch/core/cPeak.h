/**
	\file cPeak.h
	\brief The representation of a peak in a mass spectrum.
*/


#ifndef _CPEAK_H
#define _CPEAK_H

#include <string>
#include <fstream>
#include "core/cFragmentIons.h"
#include "core/cSummaryFormula.h"


using namespace std;


/**
	\brief A structure representing a peak in a mass spectrum.
*/
struct cPeak {

	/**
		\brief Summary formlula.
	*/
	cSummaryFormula formula;

	/**
		\brief Isotope summary formula.
	*/
	string isotopeformula;

	/**
		\brief Id of isotope summary formula.
	*/
	int isotopeformulaid;

	/**
		\brief MZ ratio.
	*/ 
	double mzratio;


	/**
		\brief Relative ntensity.
	*/ 
	double relativeintensity;


	/**
		\brief Absolute intensity.
	*/ 
	double absoluteintensity;


	/**
		\brief Description of a peak.
	*/
	string description;


	/**
		\brief Description id of a peak.
	*/
	int descriptionid;


	/**
		\brief m/z ratio when the peak was matched with an experimental peak.
	*/ 
	double matchedmz;


	/**
		\brief Relative intensity when the peak was matched with an experimental peak.
	*/ 
	double matchedrelativeintensity;


	/**
		\brief Absolute intensity when the peak was matched with an experimental peak.
	*/ 
	double matchedabsoluteintensity;


	/**
		\brief An error in ppm when the peak was matched with an experimental peak.
	*/ 
	double matchedppm;


	/**
		\brief Ion type corresponding to the peak.
	*/ 
	eFragmentIonType iontype;


	/**
		\brief Neutral loss type corresponding to the peak.
	*/
	int neutrallosstype;

	
	/**
		\brief Number of matches of an experimental peak (when the peak is compared to a theoretical spectrum).
	*/ 
	int matched;


	/**
		\brief An order of an experimental peak which has been matched with a theoretical peak.
	*/ 
	int matchedid;


	/**
		\brief A charge of the peak.
	*/ 
	int charge;

		
	/**
		\brief Id of a rotation of a cyclic peptide or a permutation of a branched peptide which has been matched.
	*/ 
	int rotationid;

		
	/**
		\brief An order of a peak in a series (e.g., B_5 in a B series).
	*/ 
	int seriesid;

		
	/**
		\brief Identifier of a group of peaks.
	*/ 
	int groupid;


	/**
		\brief Identifier of a compound.
	*/
	int compoundid;

		
	/**
		\brief True if the peak is an isotope peak.
	*/ 
	bool isotope;

	
	/**
		\brief True if the peak should be removed.
	*/ 
	bool removeme;


	/**
		\brief True if the peak corresponds to a scrambled fragment ion.
	*/
	bool scrambled;


	/**
		\brief True if the peak corresponds to a decoy compound.
	*/
	bool decoy;


	/**
		\brief An order id of a peak in a peaklist.
	*/
	int orderid;


	/**
		\brief The constructor.
	*/
	cPeak();


	/**
		\brief The copy constructor.
		\param peak reference to cPeak
	*/
	cPeak(const cPeak& peak);


	/**
		\brief Overloaded operator=.
		\param peak reference to cPeak
	*/
	cPeak& operator=(const cPeak& peak);


	/**
		\brief Clear the structure.
	*/
	void clear();


	/**
		\brief Test whether the structure is empty.
		\retval bool true when the structure is empty
	*/
	bool empty();


	/**
		\brief Store the structure into an output stream.
		\param os an output stream
	*/ 
	template <typename TOFStream> void store(TOFStream& os) {
		formula.store(os);
		storeString(isotopeformula, os);
		os.write((char *)&isotopeformulaid, sizeof(int));
		os.write((char *)&mzratio, sizeof(double));
		os.write((char *)&relativeintensity, sizeof(double));
		os.write((char *)&absoluteintensity, sizeof(double));
		storeString(description, os);
		os.write((char *)&descriptionid, sizeof(int));
		os.write((char *)&matchedmz, sizeof(double));
		os.write((char *)&matchedrelativeintensity, sizeof(double));
		os.write((char *)&matchedabsoluteintensity, sizeof(double));
		os.write((char *)&matchedppm, sizeof(double));
		os.write((char *)&iontype, sizeof(eFragmentIonType));
		os.write((char *)&neutrallosstype, sizeof(int));
		os.write((char *)&matched, sizeof(int));
		os.write((char *)&matchedid, sizeof(int));
		os.write((char *)&charge, sizeof(int));
		os.write((char *)&rotationid, sizeof(int));
		os.write((char *)&seriesid, sizeof(int));
		os.write((char *)&groupid, sizeof(int));
		os.write((char *)&compoundid, sizeof(int));
		os.write((char *)&isotope, sizeof(bool));
		os.write((char *)&removeme, sizeof(bool));
		os.write((char *)&scrambled, sizeof(bool));
		os.write((char *)&decoy, sizeof(bool));
		os.write((char *)&orderid, sizeof(int));
	}


	/**
		\brief Load the structure from an input stream.
		\param is an input stream
	*/ 
	template <typename TIFStream> void load(TIFStream& is) {
		formula.load(is);
		loadString(isotopeformula, is);
		is.read((char *)&isotopeformulaid, sizeof(int));
		is.read((char *)&mzratio, sizeof(double));
		is.read((char *)&relativeintensity, sizeof(double));
		is.read((char *)&absoluteintensity, sizeof(double));
		loadString(description, is);
		is.read((char *)&descriptionid, sizeof(int));
		is.read((char *)&matchedmz, sizeof(double));
		is.read((char *)&matchedrelativeintensity, sizeof(double));
		is.read((char *)&matchedabsoluteintensity, sizeof(double));
		is.read((char *)&matchedppm, sizeof(double));
		is.read((char *)&iontype, sizeof(eFragmentIonType));
		is.read((char *)&neutrallosstype, sizeof(int));
		is.read((char *)&matched, sizeof(int));
		is.read((char *)&matchedid, sizeof(int));
		is.read((char *)&charge, sizeof(int));
		is.read((char *)&rotationid, sizeof(int));
		is.read((char *)&seriesid, sizeof(int));
		is.read((char *)&groupid, sizeof(int));
		is.read((char *)&compoundid, sizeof(int));
		is.read((char *)&isotope, sizeof(bool));
		is.read((char *)&removeme, sizeof(bool));
		is.read((char *)&scrambled, sizeof(bool));
		is.read((char *)&decoy, sizeof(bool));
		is.read((char *)&orderid, sizeof(int));
	}


	/**
		\brief Check if the object equals to another object.
		\param secondpeak object for comparison
		\retval bool true if the objects are equals
	*/
	bool equals(cPeak& secondpeak);

};


#endif