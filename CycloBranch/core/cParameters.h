/**
	\file cParameters.h
	\brief Definitions of program parameters.
*/


#ifndef _CPARAMETERS_H
#define _CPARAMETERS_H

#include <iostream>
#include <fstream>
#include <set>
#include "core/utilities.h"
#include "core/cGlobalPreferences.h"
#include "core/cPeakListSeries.h"
#include "core/cBricksDatabase.h"
#include "core/cSequenceDatabase.h"


class cMainThread;


using namespace std;
using namespace boost;


/**
	\brief Peak list file formats supported by the application.
*/
enum ePeakListFileFormat {
	txt = 0,
	mgf,
	mzML,
	mzXML,
	baf,
	raw,
	dat, 
	imzML,
	mis,
	ser
};


/**
	\brief The types of scores between an experimental and a theoretical spectrum.
*/
enum eScoreType {
	number_of_matched_peaks = 0,
	sum_of_relative_intensities = 1,
	number_of_b_ions = 2,
	number_of_y_ions = 3,
	number_of_b_and_y_ions = 4,
	weighted_ratio_of_matched_peaks = 5,
	cosine_similarity = 6
};


/**
	\brief An auxiliary structure for search hints.
*/
struct hintStructure {

	/**
		\brief m/z value.
	*/
	double mz;


	/**
		\brief Relative intensity.
	*/
	double relint;


	/**
		\brief Absolute intensity.
	*/
	double absint;


	/**
		\brief Spectrum ID.
	*/
	int id;

};


/**
	\brief Check Senior's filtering rules.
	\param combarray current combination of elements
	\param valences vector of valences
	\param maxcomponents maximum number of components in a graph
	\retval bool true, if Senior's rules are ok
*/
bool checkSeniorRules(vector<int>& combarray, vector<int>& valences, int maxcomponents);


/**
	\brief Check advanced filtering rules.
	\brief noratiocheck if true, N/O ratio check is enabled
	\brief sumofmasses sum of masses
	\brief countsofelements counts of elements
	\brief namesofelelements names of elements
	\retval bool true, if advanced filtering rules are NOT ok
*/
bool checkAdvancedFilteringRules(bool noratiocheck, double sumofmasses, vector<int>& countsofelements, vector<string>& namesofelements);


/**
	\brief The class storing parameters of the application.
*/
class cParameters {

	cMainThread* os;

	void fixIntensities(cPeaksList& centroidspectrum, cPeaksList& profilespectrum);

	void pushLossItem(vector<neutralLoss>& lossitems, string lossstr);

	//double getMassAndCounts(vector<int>& combarray, vector<int>& countsofelements, vector<double>& massesofelements);


public:


	/**
		\brief Definitions of ion types.
    */
	cFragmentIons iondefinitions;
	

	/**
		\brief The type of analyzed peptide.
    */
    ePeptideType peptidetype;


	/**
		\brief The filenames of peaklists.
    */
    vector<string> peaklistfilenames;


	/**
		\brief Original input line with peaklist(s).
	*/
	string originalpeaklistfilenames;


	/**
		\brief Use profile data.
	*/
	bool useprofiledata;


	/**
		\brief Convert profile data.
	*/
	bool convertprofiledata;


	/**
		\brief Profile data file name.
	*/
	string profiledatafilename;


	/**
		\brief Line spectra processing method (baf).
	*/
	int linebafprocessing;


	/**
		\brief The file formats of peaklists.
    */
	vector<ePeakListFileFormat> peaklistfileformats;


	/**
		\brief A structure representing a vector of series of peaklists.
    */
	vector<cPeakListSeries> peaklistseriesvector;


	/**
		\brief Scan number.
    */
    int scannumber;


	/**
		\brief Precursor mass of the peptide.
    */
    double precursormass;


	/**
		\brief An adduct of a precursor ion.
    */
    string precursoradduct;


	/**
		\brief A list of parsed metal adducts from \a precursoradduct.
    */
    vector<string> metaladducts;


	/**
		\brief Precursor mass error tolerance (ppm).
    */
    double precursormasserrortolerance;


	/**
		\brief The charge of the precursor ion.
    */
    int precursorcharge;


	/**
		\brief Fragment mass error tolerance (ppm).
    */
    double fragmentmasserrortolerance;


	/**
		\brief Minimum relative intensity threshold.
	*/
	double minimumrelativeintensitythreshold;


	/**
		\brief Minimum absolute intensity threshold.
	*/
	unsigned minimumabsoluteintensitythreshold;


	/**
		\brief Minimum m/z ratio.
    */
    double minimummz;


	/**
		\brief Maximum m/z ratio.
	*/
	double maximummz;


	/**
		\brief Minimum retention time.
	*/
	double minimumrt;


	/**
		\brief Maximum retention time.
	*/
	double maximumrt;


	/**
		\brief FWHM.
    */
    double fwhm;


	/**
		\brief Remove Gibbs peaks.
	*/
	bool removegibbspeaks;


	/**
		\brief Enable lock mass.
	*/
	bool enablelockmass;


	/**
		\brief Lock mass value.
	*/
	double lockmassvalue;


	/**
		\brief Enable 54Fe/56Fe ratio.
	*/
	bool enableratio54Fe56Fe;


	/**
		\brief Minimum ratio 54Fe/56Fe.
	*/
	double minratio54Fe56Fe;


	/**
		\brief Maximum ratio 54Fe/56Fe.
	*/
	double maxratio54Fe56Fe;


	/**
		\brief Enable 60Ni/58Ni ratio.
	*/
	bool enableratio60Ni58Ni;


	/**
		\brief Minimum ratio 60Ni/58Ni.
	*/
	double minratio60Ni58Ni;


	/**
		\brief Maximum ratio 60Ni/58Ni.
	*/
	double maxratio60Ni58Ni;


	/**
		\brief Enable 62Ni/58Ni ratio.
	*/
	bool enableratio62Ni58Ni;


	/**
		\brief Minimum ratio 62Ni/58Ni.
	*/
	double minratio62Ni58Ni;


	/**
		\brief Maximum ratio 62Ni/58Ni.
	*/
	double maxratio62Ni58Ni;


	/**
		\brief Enable 65Cu/63Cu ratio.
	*/
	bool enableratio65Cu63Cu;


	/**
		\brief Minimum ratio 65Cu/63Cu.
	*/
	double minratio65Cu63Cu;


	/**
		\brief Maximum ratio 65Cu/63Cu.
	*/
	double maxratio65Cu63Cu;


	/**
		\brief Enable 66Zn/64Zn ratio.
	*/
	bool enableratio66Zn64Zn;


	/**
		\brief Minimum ratio 66Zn/64Zn.
	*/
	double minratio66Zn64Zn;


	/**
		\brief Maximum ratio 66Zn/64Zn.
	*/
	double maxratio66Zn64Zn;


	/**
		\brief Enable 67Zn/64Zn ratio.
	*/
	bool enableratio67Zn64Zn;


	/**
		\brief Minimum ratio 67Zn/64Zn.
	*/
	double minratio67Zn64Zn;


	/**
		\brief Maximum ratio 67Zn/64Zn.
	*/
	double maxratio67Zn64Zn;


	/**
		\brief Enable 68Zn/64Zn ratio.
	*/
	bool enableratio68Zn64Zn;


	/**
		\brief Minimum ratio 68Zn/64Zn.
	*/
	double minratio68Zn64Zn;


	/**
		\brief Maximum ratio 68Zn/64Zn.
	*/
	double maxratio68Zn64Zn;


	/**
		\brief Enable 13C/12C ratio.
	*/
	bool enableratio13C12C;


	/**
		\brief Minimum ratio 13C/12C.
	*/
	double minratio13C12C;


	/**
		\brief Maximum ratio 13C/12C.
	*/
	double maxratio13C12C;


	/**
		\brief Check for false positive annotations of 13C.
	*/
	bool falsepositive13C;


	/**
		\brief Check for protonated ion if a sodium adduct ion is detected.
	*/
	bool protonatedforNa;


	/**
		\brief Check for protonated ion if a potassium adduct ion is detected.
	*/
	bool protonatedforK;


	/**
		\brief Enable fast preprocessing.
	*/
	bool enablefastpreprocessing;


	/**
		\brief A file name of a bricks database.
    */
    string bricksdatabasefilename;


	/**
		\brief A structure representing a database of bricks.
    */
    cBricksDatabase bricksdatabase;


	/**
		\brief The maximum number of bricks in combination (at the beginning of a spectrum).
    */
    int maximumbricksincombinationbegin;


	/**
		\brief The maximum number of bricks in combination (in the middle of a spectrum).
    */
	int maximumbricksincombinationmiddle;


	/**
		\brief The maximum number of bricks in combination (at the end of a spectrum).
    */
	int maximumbricksincombinationend;


	/**
		\brief The global maximum number of bricks in combination (maximum from \a maximumbricksincombinationbegin, \a maximumbricksincombinationmiddle and \a maximumbricksincombinationend).
    */
	int maximumbricksincombination;


	/**
		\brief The maximum cummulative mass of bricks.
    */
    double maximumcumulativemass;


	/**
		\brief A file with modifications.
    */
    string modificationsfilename;


	/**
		\brief Maximum number of threads.
    */
    int maximumnumberofthreads;


	/**
		\brief Program mode.
    */
	eModeType mode;


	/**
		\brief A type of score.
    */
    eScoreType scoretype;

	
	/**
		\brief Maximum number of combined neutral losses.
	*/
	int maximumcombinedlosses;


	/**
		\brief Maximum number of combined chemical elements.
	*/
	int maximumcombinedelements;


	/**
		\brief True when matches of peaks which do not have parent peaks are removed.
    */
    //bool clearhitswithoutparent;


	/**
		\brief Report unmatched theoretical peaks.
	*/
	bool reportunmatchedtheoreticalpeaks;


	/**
		\brief True when complete isotope pattern is generated.
	*/
	bool generateisotopepattern;


	/**
		\brief The minimum number of peaks in a matched pattern.
	*/
	int minimumpatternsize;


	/**
		\brief The minimum number of consecutive scans in which a compound must be identified to be reported (LC-MS data only).
	*/
	int minimumfeaturesize;


	/**
		\brief The minimum number of ion types which must be matched to report a given compound.
	*/
	int minimumiontypes;


	/**
		\brief Apply Senior's filtering rules.
	*/
	bool basicformulacheck;


	/**
		\brief Advanced filtering rules are aplied if compounds are generated in MS mode.
	*/
	bool advancedformulacheck;


	/**
		\brief Check N/O ratio.
	*/
	bool noratiocheck;


	/**
		\brief Calculate FDRs.
	*/
	bool calculatefdrs;


	/**
		\brief Minimum relative intensity of the most intense peak in an isotopic pattern.
	*/
	double minimumannotationintensityrelative;


	/**
		\brief Minimum absolute intensity of the most intense peak in an isotopic pattern.
	*/
	unsigned minimumannotationintensityabsolute;


	/**
		\brief Maximum m/z tolerance of matched isotopes.
	*/
	double mzdifftolerance;


	/**
		\brief Maximum tolerance of intensities of matched isotopes.
	*/
	double intensitytolerance;


	/**
		\brief True if the N-terminus of a linear peptide is cyclized.
    */
	bool cyclicnterminus;


	/**
		\brief True if the C-terminus of a linear peptide is cyclized.
    */
	bool cycliccterminus;


	/**
		\brief True if the internal fragments are generated.
	*/
	bool internalfragments;


	/**
		\brief True if the detection of scrambled ions is enabled.
    */
    bool enablescrambling;


	/**
		\brief True if the similarity search is enabled.
    */
    bool similaritysearch;


	/**
		\brief True if the order of polyketide blocks is regularly changed.
    */
    bool regularblocksorder;


	/**
		\brief Maximum number of reported hits.
    */
    int hitsreported;


	/**
		\brief A sequence tag.
    */
    string sequencetag;


	/**
		\brief A copy of sequence tag.
    */
    string originalsequencetag;


	/**
		\brief A searched sequence.
    */
    string searchedsequence;


	/**
		\brief A copy of searched sequence.
    */
    string originalsearchedsequence;


	/**
		\brief N-terminal modification of a searched peptide.
    */
    string searchedsequenceNtermmodif;

	
	/**
		\brief C-terminal modification of a searched peptide.
    */
	string searchedsequenceCtermmodif;

	
	/**
		\brief Terminal modification of a branch of searched branched peptide.
    */
	string searchedsequenceTmodif;


	/**
		\brief Formula of searched sequence.
	*/
	string searchedsequenceformula;


	/**
		\brief Maximum number of peptide sequence candidates.
    */
    int maximumnumberofcandidates;


	/**
		\brief The identifier of an action with edges forming incomplete paths.
    */
    int blindedges;


	/**
		\brief A file name of a sequence database.
    */
    string sequencedatabasefilename;


	/**
		\brief A structure representing a database of sequences.
    */
    cSequenceDatabase sequencedatabase;


	/**
		\brief A vector of searched N-terminal and C-terminal modifications.
    */
    vector<cFragmentIonType> searchedmodifications;


	/**
		\brief A vector of fragment ion types generated in the de novo graph.
    */
    vector<eFragmentIonType> fragmentionsfordenovograph;


	/**
		\brief A vector of ion types generated in theoretical conventional mass spectra.
	*/
	vector<cIonType> ionsfortheoreticalspectraMS1;


	/**
		\brief A vector of ion types generated in theoretical fragment ion spectra.
	*/
	vector<eFragmentIonType> ionsfortheoreticalspectraMS2;


	/**
		\brief A vector of all neutral losses.
	*/
	vector<neutralLoss> neutrallossesdefinitions;


	/**
		\brief A vector of all neutral losses (without combinations of losses).
	*/
	vector<neutralLoss> originalneutrallossesdefinitions;


	/**
		\brief A vector of neutral losses generated in theoretical spectra.
	*/
	vector<int> neutrallossesfortheoreticalspectra;


	/**
		\brief A number of generated combinations of neutral losses.
	*/
	int numberofgeneratedneutrallosses;


	/**
		\brief A vector of neutral losses generated in theoretical spectra (without combinations).
	*/
	vector<int> originalneutrallossesfortheoreticalspectra;


	/**
		\brief A vector of all elements (without combinations).
	*/
	vector<neutralLoss> originalelementsdefinitions;


	/**
		\brief A vector of elements used when generating compounds (without combinations).
	*/
	vector<int> originalelementsfortheoreticalspectra;


	/**
		\brief A vector of peak descriptions.
	*/
	vector<string> peakidtodesc;


	/**
		\brief A vector of isotope formula descriptions.
	*/
	vector<string> isotopeformulaidtodesc;


	/**
		\brief An auxiliary map to store search results from PubChem.
	*/
	map<string, int> pchemresults;


	/**
		\brief An auxiliary map to store search results from Wikidata.
	*/
	map<string, int> wikidataresults;


	/**
		\brief An auxiliary map to store search results from AI.
	*/
	map<string, int> airesults;


	/**
		\brief Max count of pixel x - parsed from imzML file.
	*/
	int defaultmaxx;


	/**
		\brief Max count of pixel y - parsed from imzML file.
	*/
	int defaultmaxy;


	/**
		\brief Pixel size x - parsed from imzML file.
	*/
	int defaultpixelsizex;


	/**
		\brief Pixel size y - parsed from imzML file.
	*/
	int defaultpixelsizey;


	/**
		\brief Vendor type.
	*/
	eVendorType vendor;


	/**
		\brief The constructor.
	*/ 
	cParameters();


	/**
		\brief Clear the structure.
	*/ 
	void clear();


	/**
		\brief Test restrictions of parameters and prepare some internal parameters.
		\param terminatecomputation reference to a variable determining that the computation must be stopped
		\retval int -1 when an error occurred, 0 otherwise
	*/ 
	int checkAndPrepare(bool& terminatecomputation);


	/**
		\brief Prepare neutral losses and compounds.
		\param terminatecomputation reference to a variable determining that the computation must be stopped
		\retval int -1 when an error occurred, 0 otherwise
	*/
	int prepareLossesAndCompounds(bool& terminatecomputation);


	/**
		\brief Check if the names of modifications used in a sequence are correct.
		\param sequence an input sequence
		\param startmodifid an output identifier of a start modification
		\param endmodifid an output identifier of an end modification
		\param middlemodifid an output identifier of a branch modification
		\param errormessage an output error message if failed
		\retval bool true if success
	*/
	bool checkModifications(cSequence& sequence, int& startmodifid, int& endmodifid, int& middlemodifid, string& errormessage);


	/**
		\brief Print parameters to a string.
		\retval string string with parameters
	*/ 
	string printToString();


	/**
		\brief Set the ouput stream.
		\param os reference to the main thread of the application (output stream)
	*/ 
	void setOutputStream(cMainThread& os);


	/**
		\brief Update definitions of fragment ions when \a cyclicnterminus, \a cycliccterminus or \a precursoradduct have been changed.
	*/ 
	void updateFragmentDefinitions();


	/**
		\brief Calculate a list of neutral losses.
		\param terminatecomputation reference to a variable determining that the computation must be stopped
		\param errormessage an error message if failed
		\retval int -1 when an error occurred, 0 otherwise
	*/
	int calculateNeutralLosses(bool& terminatecomputation, string& errormessage);


	/**
		\brief Generate compounds.
		\param terminatecomputation reference to a variable determining that the computation must be stopped
		\param errormessage an error message if failed
		\retval int -1 when an error occurred, 0 otherwise
	*/
	int generateCompounds(bool& terminatecomputation, string& errormessage);


	/**
		\brief Check if a compound can be detected in experimental spectra (a preprocessing step during the de novo analysis in MS1 level).
		\param hintsvector an auxiliary vector of vectors containing experimental peaks from all spectra in a given dataset
		\param ionsfortheoreticalspectraMS1hasFe determines if the ion types to be searched include Fe
		\param ionsfortheoreticalspectraMS1hasNi determines if the ion types to be searched include Ni
		\param ionsfortheoreticalspectraMS1hasCu determines if the ion types to be searched include Cu
		\param ionsfortheoreticalspectraMS1hasZn determines if the ion types to be searched include Zn
		\param ionsfortheoreticalspectraMS1hasNa determines if the ion types to be searched include Na
		\param ionsfortheoreticalspectraMS1hasK determines if the ion types to be searched include K
		\param ionssize the number of ion types to be searched
		\param sumofmasses sum of masses of chemical elements in the tested formula
		\param fileids an output set of ids of datasets containing given compound
		\param kstarts an auxiliary vector determining the ranges of spectra to be searched (starting ids)
		\param kends an auxiliary vector determining the ranges of spectra to be searched (ending ids)
	*/
	void checkDatasetsForDeNovo(vector<vector<hintStructure> >& hintsvector, vector<bool>& ionsfortheoreticalspectraMS1hasFe, vector<bool>& ionsfortheoreticalspectraMS1hasNi, vector<bool>& ionsfortheoreticalspectraMS1hasCu, vector<bool>& ionsfortheoreticalspectraMS1hasZn, vector<bool>& ionsfortheoreticalspectraMS1hasNa, vector<bool>& ionsfortheoreticalspectraMS1hasK, size_t ionssize, double sumofmasses, set<int>& fileids, vector<int>& kstarts, vector<int>& kends);


	/**
		\brief Store the structure into an output stream.
		\param os an output stream
	*/ 
	template <typename TOFStream> void store(TOFStream& os) {
		int size;
		string s;

		iondefinitions.store(os);

		os.write((char *)&peptidetype, sizeof(ePeptideType));

		size = (int)peaklistfilenames.size();
		os.write((char *)&size, sizeof(int));
		for (int i = 0; i < size; i++) {
			storeString(peaklistfilenames[i], os);
		}

		storeString(originalpeaklistfilenames, os);

		size = (int)peaklistfileformats.size();
		os.write((char *)&size, sizeof(int));
		for (int i = 0; i < size; i++) {
			os.write((char *)&peaklistfileformats[i], sizeof(ePeakListFileFormat));
		}

		size = (int)peaklistseriesvector.size();
		os.write((char *)&size, sizeof(int));
		for (int i = 0; i < size; i++) {
			peaklistseriesvector[i].store(os);
		}

		os.write((char *)&useprofiledata, sizeof(bool));
		os.write((char *)&convertprofiledata, sizeof(bool));

		storeString(profiledatafilename, os);

		os.write((char *)&linebafprocessing, sizeof(int));

		os.write((char *)&scannumber, sizeof(int));
		os.write((char *)&precursormass, sizeof(double));

		storeString(precursoradduct, os);
		storeStringVector(metaladducts, os);

		os.write((char *)&precursormasserrortolerance, sizeof(double));
		os.write((char *)&precursorcharge, sizeof(int));
		os.write((char *)&fragmentmasserrortolerance, sizeof(double));
		os.write((char *)&minimumrelativeintensitythreshold, sizeof(double));
		os.write((char *)&minimumabsoluteintensitythreshold, sizeof(unsigned));
		os.write((char *)&minimummz, sizeof(double));
		os.write((char *)&maximummz, sizeof(double));
		os.write((char *)&minimumrt, sizeof(double));
		os.write((char *)&maximumrt, sizeof(double));
		os.write((char *)&fwhm, sizeof(double));
		os.write((char*)&removegibbspeaks, sizeof(bool));

		os.write((char*)&enablelockmass, sizeof(bool));
		os.write((char *)&lockmassvalue, sizeof(double));

		os.write((char *)&enableratio54Fe56Fe, sizeof(bool));
		os.write((char *)&enableratio60Ni58Ni, sizeof(bool));
		os.write((char *)&enableratio62Ni58Ni, sizeof(bool));
		os.write((char *)&enableratio65Cu63Cu, sizeof(bool));
		os.write((char *)&enableratio66Zn64Zn, sizeof(bool));
		os.write((char *)&enableratio67Zn64Zn, sizeof(bool));
		os.write((char *)&enableratio68Zn64Zn, sizeof(bool));
		os.write((char *)&enableratio13C12C, sizeof(bool));

		os.write((char *)&minratio54Fe56Fe, sizeof(double));
		os.write((char *)&maxratio54Fe56Fe, sizeof(double));

		os.write((char *)&minratio60Ni58Ni, sizeof(double));
		os.write((char *)&maxratio60Ni58Ni, sizeof(double));

		os.write((char *)&minratio62Ni58Ni, sizeof(double));
		os.write((char *)&maxratio62Ni58Ni, sizeof(double));

		os.write((char *)&minratio65Cu63Cu, sizeof(double));
		os.write((char *)&maxratio65Cu63Cu, sizeof(double));

		os.write((char *)&minratio66Zn64Zn, sizeof(double));
		os.write((char *)&maxratio66Zn64Zn, sizeof(double));

		os.write((char *)&minratio67Zn64Zn, sizeof(double));
		os.write((char *)&maxratio67Zn64Zn, sizeof(double));

		os.write((char *)&minratio68Zn64Zn, sizeof(double));
		os.write((char *)&maxratio68Zn64Zn, sizeof(double));

		os.write((char *)&minratio13C12C, sizeof(double));
		os.write((char *)&maxratio13C12C, sizeof(double));

		os.write((char*)&falsepositive13C, sizeof(bool));

		os.write((char*)&protonatedforNa, sizeof(bool));
		os.write((char*)&protonatedforK, sizeof(bool));

		os.write((char *)&enablefastpreprocessing, sizeof(bool));

		storeString(bricksdatabasefilename, os);
		bricksdatabase.store(os);

		os.write((char *)&maximumbricksincombinationbegin, sizeof(int));
		os.write((char *)&maximumbricksincombinationmiddle, sizeof(int));
		os.write((char *)&maximumbricksincombinationend, sizeof(int));
		os.write((char *)&maximumbricksincombination, sizeof(int));
		os.write((char *)&maximumcumulativemass, sizeof(double));
		storeString(modificationsfilename, os);

		size = (int)searchedmodifications.size();
		os.write((char *)&size, sizeof(int));
		for (int i = 0; i < (int)searchedmodifications.size(); i++) {
			searchedmodifications[i].store(os);
		}

		os.write((char *)&maximumnumberofthreads, sizeof(int));
		os.write((char *)&mode, sizeof(eModeType));
		os.write((char *)&scoretype, sizeof(eScoreType));
		os.write((char *)&maximumcombinedlosses, sizeof(int));
		os.write((char *)&maximumcombinedelements, sizeof(int));
		//os.write((char *)&clearhitswithoutparent, sizeof(bool));
		os.write((char *)&reportunmatchedtheoreticalpeaks, sizeof(bool));
		os.write((char *)&generateisotopepattern, sizeof(bool));
		os.write((char *)&minimumpatternsize, sizeof(int));
		os.write((char *)&minimumfeaturesize, sizeof(int));
		os.write((char *)&minimumiontypes, sizeof(int));
		os.write((char *)&basicformulacheck, sizeof(bool));
		os.write((char *)&advancedformulacheck, sizeof(bool));
		os.write((char *)&noratiocheck, sizeof(bool));
		os.write((char *)&calculatefdrs, sizeof(bool));
		os.write((char *)&minimumannotationintensityrelative, sizeof(double));
		os.write((char *)&minimumannotationintensityabsolute, sizeof(unsigned));
		os.write((char *)&mzdifftolerance, sizeof(double));
		os.write((char *)&intensitytolerance, sizeof(double));
		os.write((char *)&cyclicnterminus, sizeof(bool));
		os.write((char *)&cycliccterminus, sizeof(bool));
		os.write((char *)&internalfragments, sizeof(bool));
		os.write((char *)&enablescrambling, sizeof(bool));
		os.write((char *)&similaritysearch, sizeof(bool));
		os.write((char *)&regularblocksorder, sizeof(bool));
		os.write((char *)&hitsreported, sizeof(int));

		storeString(sequencetag, os);
		storeString(originalsequencetag, os);
		storeString(searchedsequence, os);
		storeString(originalsearchedsequence, os);
		storeString(searchedsequenceNtermmodif, os);
		storeString(searchedsequenceCtermmodif, os);
		storeString(searchedsequenceTmodif, os);
		storeString(searchedsequenceformula, os);

		os.write((char *)&maximumnumberofcandidates, sizeof(int));
		os.write((char *)&blindedges, sizeof(int));

		storeString(sequencedatabasefilename, os);
		sequencedatabase.store(os);

		size = (int)fragmentionsfordenovograph.size();
		os.write((char *)&size, sizeof(int));
		for (int i = 0; i < (int)fragmentionsfordenovograph.size(); i++) {
			os.write((char *)&fragmentionsfordenovograph[i], sizeof(eFragmentIonType));
		}

		size = (int)ionsfortheoreticalspectraMS1.size();
		os.write((char *)&size, sizeof(int));
		for (int i = 0; i < (int)ionsfortheoreticalspectraMS1.size(); i++) {
			ionsfortheoreticalspectraMS1[i].store(os);
		}

		size = (int)ionsfortheoreticalspectraMS2.size();
		os.write((char *)&size, sizeof(int));
		for (int i = 0; i < (int)ionsfortheoreticalspectraMS2.size(); i++) {
			os.write((char *)&ionsfortheoreticalspectraMS2[i], sizeof(eFragmentIonType));
		}

		size = (int)neutrallossesdefinitions.size();
		os.write((char *)&size, sizeof(int));
		for (int i = 0; i < (int)neutrallossesdefinitions.size(); i++) {
			neutrallossesdefinitions[i].store(os);
		}

		size = (int)originalneutrallossesdefinitions.size();
		os.write((char *)&size, sizeof(int));
		for (int i = 0; i < (int)originalneutrallossesdefinitions.size(); i++) {
			originalneutrallossesdefinitions[i].store(os);
		}

		size = (int)neutrallossesfortheoreticalspectra.size();
		os.write((char *)&size, sizeof(int));
		for (int i = 0; i < (int)neutrallossesfortheoreticalspectra.size(); i++) {
			os.write((char *)&neutrallossesfortheoreticalspectra[i], sizeof(int));
		}

		size = (int)originalneutrallossesfortheoreticalspectra.size();
		os.write((char *)&size, sizeof(int));
		for (int i = 0; i < (int)originalneutrallossesfortheoreticalspectra.size(); i++) {
			os.write((char *)&originalneutrallossesfortheoreticalspectra[i], sizeof(int));
		}

		os.write((char *)&numberofgeneratedneutrallosses, sizeof(int));

		size = (int)originalelementsdefinitions.size();
		os.write((char *)&size, sizeof(int));
		for (int i = 0; i < (int)originalelementsdefinitions.size(); i++) {
			originalelementsdefinitions[i].store(os);
		}

		size = (int)originalelementsfortheoreticalspectra.size();
		os.write((char *)&size, sizeof(int));
		for (int i = 0; i < (int)originalelementsfortheoreticalspectra.size(); i++) {
			os.write((char *)&originalelementsfortheoreticalspectra[i], sizeof(int));
		}

		storeStringVector(peakidtodesc, os);
		storeStringVector(isotopeformulaidtodesc, os);
		storeStringIntMap(pchemresults, os);
		storeStringIntMap(wikidataresults, os);
		storeStringIntMap(airesults, os);

		os.write((char *)&defaultmaxx, sizeof(int));
		os.write((char *)&defaultmaxy, sizeof(int));
		os.write((char *)&defaultpixelsizex, sizeof(int));
		os.write((char *)&defaultpixelsizey, sizeof(int));
		os.write((char *)&vendor, sizeof(eVendorType));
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
		string s;

		os = 0;

		iondefinitions.load(is);

		is.read((char *)&peptidetype, sizeof(ePeptideType));

		if (isCompatibleVersion(fileversionpart1, fileversionpart2, fileversionpart3, 2, 1, 0)) {
			is.read((char *)&size, sizeof(int));
			peaklistfilenames.resize(size);
			for (int i = 0; i < size; i++) {
				loadString(peaklistfilenames[i], is);
			}

			loadString(originalpeaklistfilenames, is);

			is.read((char *)&size, sizeof(int));
			peaklistfileformats.resize(size);
			for (int i = 0; i < size; i++) {
				is.read((char *)&peaklistfileformats[i], sizeof(ePeakListFileFormat));
			}

			is.read((char *)&size, sizeof(int));
			peaklistseriesvector.resize(size);
			for (int i = 0; i < size; i++) {
				peaklistseriesvector[i].load(is, fileversionpart1, fileversionpart2, fileversionpart3);
			}
		}
		else {
			peaklistfilenames.resize(1);
			loadString(peaklistfilenames[0], is);

			originalpeaklistfilenames = peaklistfilenames[0];

			peaklistfileformats.resize(1);
			is.read((char *)&peaklistfileformats[0], sizeof(ePeakListFileFormat));

			peaklistseriesvector.resize(1);
			peaklistseriesvector[0].load(is, fileversionpart1, fileversionpart2, fileversionpart3);
		}

		is.read((char *)&useprofiledata, sizeof(bool));
		is.read((char *)&convertprofiledata, sizeof(bool));

		loadString(profiledatafilename, is);

		if (isCompatibleVersion(fileversionpart1, fileversionpart2, fileversionpart3, 2, 0, 18)) {
			is.read((char *)&linebafprocessing, sizeof(int));
		}
		else {
			linebafprocessing = 0;
		}

		is.read((char *)&scannumber, sizeof(int));
		is.read((char *)&precursormass, sizeof(double));

		loadString(precursoradduct, is);
		loadStringVector(metaladducts, is);

		is.read((char *)&precursormasserrortolerance, sizeof(double));
		is.read((char *)&precursorcharge, sizeof(int));
		is.read((char *)&fragmentmasserrortolerance, sizeof(double));
		is.read((char *)&minimumrelativeintensitythreshold, sizeof(double));
		is.read((char *)&minimumabsoluteintensitythreshold, sizeof(unsigned));
		is.read((char *)&minimummz, sizeof(double));
		is.read((char *)&maximummz, sizeof(double));

		if (isCompatibleVersion(fileversionpart1, fileversionpart2, fileversionpart3, 2, 0, 29)) {
			is.read((char *)&minimumrt, sizeof(double));
			is.read((char *)&maximumrt, sizeof(double));
		}
		else {
			minimumrt = 0;
			maximumrt = 0;
		}

		is.read((char *)&fwhm, sizeof(double));

		if (isCompatibleVersion(fileversionpart1, fileversionpart2, fileversionpart3, 2, 1, 120)) {
			is.read((char*)&removegibbspeaks, sizeof(bool));
		}
		else {
			removegibbspeaks = false;
		}

		if (isCompatibleVersion(fileversionpart1, fileversionpart2, fileversionpart3, 2, 1, 123)) {
			is.read((char *)&enablelockmass, sizeof(bool));
			is.read((char *)&lockmassvalue, sizeof(double));
		}
		else {
			enablelockmass = false;
			lockmassvalue = 0;
		}

		if (isCompatibleVersion(fileversionpart1, fileversionpart2, fileversionpart3, 2, 1, 34)) {
			is.read((char *)&enableratio54Fe56Fe, sizeof(bool));
			is.read((char *)&enableratio60Ni58Ni, sizeof(bool));
			is.read((char *)&enableratio62Ni58Ni, sizeof(bool));
			is.read((char *)&enableratio65Cu63Cu, sizeof(bool));
			is.read((char *)&enableratio66Zn64Zn, sizeof(bool));
			is.read((char *)&enableratio67Zn64Zn, sizeof(bool));
			is.read((char *)&enableratio68Zn64Zn, sizeof(bool));
		}
		else {
			enableratio54Fe56Fe = true;
			enableratio60Ni58Ni = true;
			enableratio62Ni58Ni = true;
			enableratio65Cu63Cu = true;
			enableratio66Zn64Zn = true;
			enableratio67Zn64Zn = true;
			enableratio68Zn64Zn = true;
		}

		if (isCompatibleVersion(fileversionpart1, fileversionpart2, fileversionpart3, 2, 1, 46)) {
			is.read((char *)&enableratio13C12C, sizeof(bool));
		}
		else {
			enableratio13C12C = true;
		}

		if (isCompatibleVersion(fileversionpart1, fileversionpart2, fileversionpart3, 2, 0, 37)) {
			is.read((char *)&minratio54Fe56Fe, sizeof(double));
			is.read((char *)&maxratio54Fe56Fe, sizeof(double));
		}
		else {
			minratio54Fe56Fe = 0;
			maxratio54Fe56Fe = 0.1;
		}

		if (isCompatibleVersion(fileversionpart1, fileversionpart2, fileversionpart3, 2, 1, 33)) {
			is.read((char *)&minratio60Ni58Ni, sizeof(double));
			is.read((char *)&maxratio60Ni58Ni, sizeof(double));

			is.read((char *)&minratio62Ni58Ni, sizeof(double));
			is.read((char *)&maxratio62Ni58Ni, sizeof(double));

			is.read((char *)&minratio65Cu63Cu, sizeof(double));
			is.read((char *)&maxratio65Cu63Cu, sizeof(double));

			is.read((char *)&minratio66Zn64Zn, sizeof(double));
			is.read((char *)&maxratio66Zn64Zn, sizeof(double));

			is.read((char *)&minratio67Zn64Zn, sizeof(double));
			is.read((char *)&maxratio67Zn64Zn, sizeof(double));

			is.read((char *)&minratio68Zn64Zn, sizeof(double));
			is.read((char *)&maxratio68Zn64Zn, sizeof(double));
		}
		else {
			minratio60Ni58Ni = 0;
			maxratio60Ni58Ni = 0.5;

			minratio62Ni58Ni = 0;
			maxratio62Ni58Ni = 0.1;

			minratio65Cu63Cu = 0;
			maxratio65Cu63Cu = 0.6;

			minratio66Zn64Zn = 0;
			maxratio66Zn64Zn = 0.7;

			minratio67Zn64Zn = 0;
			maxratio67Zn64Zn = 0.2;

			minratio68Zn64Zn = 0;
			maxratio68Zn64Zn = 0.5;
		}

		if (isCompatibleVersion(fileversionpart1, fileversionpart2, fileversionpart3, 2, 1, 46)) {
			is.read((char *)&minratio13C12C, sizeof(double));
			is.read((char *)&maxratio13C12C, sizeof(double));
		}
		else {
			minratio13C12C = 0;
			maxratio13C12C = 1.0;
		}

		if (isCompatibleVersion(fileversionpart1, fileversionpart2, fileversionpart3, 2, 1, 96)) {
			is.read((char*)&falsepositive13C, sizeof(bool));
		}
		else {
			falsepositive13C = false;
		}

		if (isCompatibleVersion(fileversionpart1, fileversionpart2, fileversionpart3, 2, 1, 129)) {
			is.read((char*)&protonatedforNa, sizeof(bool));
		}
		else {
			protonatedforNa = false;
		}

		if (isCompatibleVersion(fileversionpart1, fileversionpart2, fileversionpart3, 2, 1, 129)) {
			is.read((char*)&protonatedforK, sizeof(bool));
		}
		else {
			protonatedforK = false;
		}

		if (isCompatibleVersion(fileversionpart1, fileversionpart2, fileversionpart3, 2, 1, 53)) {
			is.read((char *)&enablefastpreprocessing, sizeof(bool));
		}
		else {
			enablefastpreprocessing = true;
		}

		loadString(bricksdatabasefilename, is);
		bricksdatabase.load(is);

		is.read((char *)&maximumbricksincombinationbegin, sizeof(int));
		is.read((char *)&maximumbricksincombinationmiddle, sizeof(int));
		is.read((char *)&maximumbricksincombinationend, sizeof(int));
		is.read((char *)&maximumbricksincombination, sizeof(int));
		is.read((char *)&maximumcumulativemass, sizeof(double));
		loadString(modificationsfilename, is);

		is.read((char *)&size, sizeof(int));
		searchedmodifications.resize(size);
		for (int i = 0; i < (int)searchedmodifications.size(); i++) {
			searchedmodifications[i].load(is);
		}

		is.read((char *)&maximumnumberofthreads, sizeof(int));
		is.read((char *)&mode, sizeof(eModeType));
		is.read((char *)&scoretype, sizeof(eScoreType));
		is.read((char *)&maximumcombinedlosses, sizeof(int));

		if (isCompatibleVersion(fileversionpart1, fileversionpart2, fileversionpart3, 2, 0, 33)) {
			is.read((char *)&maximumcombinedelements, sizeof(int));
		}
		else {
			if (mode == compoundsearch) {
				maximumcombinedelements = maximumcombinedlosses;
			}
			else {
				maximumcombinedelements = 200;
			}
		}

		//is.read((char *)&clearhitswithoutparent, sizeof(bool));
		is.read((char *)&reportunmatchedtheoreticalpeaks, sizeof(bool));
		is.read((char *)&generateisotopepattern, sizeof(bool));
		is.read((char *)&minimumpatternsize, sizeof(int));
		is.read((char *)&minimumfeaturesize, sizeof(int));
		is.read((char *)&minimumiontypes, sizeof(int));
		is.read((char *)&basicformulacheck, sizeof(bool));
		is.read((char *)&advancedformulacheck, sizeof(bool));
		is.read((char *)&noratiocheck, sizeof(bool));

		if (isCompatibleVersion(fileversionpart1, fileversionpart2, fileversionpart3, 2, 0, 11)) {
			is.read((char *)&calculatefdrs, sizeof(bool));
		}
		else {
			calculatefdrs = true;
		}

		if (isCompatibleVersion(fileversionpart1, fileversionpart2, fileversionpart3, 2, 1, 1)) {
			is.read((char *)&minimumannotationintensityrelative, sizeof(double));
			is.read((char *)&minimumannotationintensityabsolute, sizeof(unsigned));
		}
		else {
			minimumannotationintensityrelative = 0;
			minimumannotationintensityabsolute = 0;
		}

		is.read((char *)&mzdifftolerance, sizeof(double));
		is.read((char *)&intensitytolerance, sizeof(double));
		is.read((char *)&cyclicnterminus, sizeof(bool));
		is.read((char *)&cycliccterminus, sizeof(bool));
		is.read((char *)&internalfragments, sizeof(bool));
		is.read((char *)&enablescrambling, sizeof(bool));
		is.read((char *)&similaritysearch, sizeof(bool));
		is.read((char *)&regularblocksorder, sizeof(bool));
		is.read((char *)&hitsreported, sizeof(int));

		loadString(sequencetag, is);
		loadString(originalsequencetag, is);
		loadString(searchedsequence, is);
		loadString(originalsearchedsequence, is);
		loadString(searchedsequenceNtermmodif, is);
		loadString(searchedsequenceCtermmodif, is);
		loadString(searchedsequenceTmodif, is);
		loadString(searchedsequenceformula, is);

		is.read((char *)&maximumnumberofcandidates, sizeof(int));
		is.read((char *)&blindedges, sizeof(int));

		loadString(sequencedatabasefilename, is);
		sequencedatabase.load(is, fileversionpart1, fileversionpart2, fileversionpart3);

		is.read((char *)&size, sizeof(int));
		fragmentionsfordenovograph.resize(size);
		for (int i = 0; i < (int)fragmentionsfordenovograph.size(); i++) {
			is.read((char *)&fragmentionsfordenovograph[i], sizeof(eFragmentIonType));
		}

		is.read((char *)&size, sizeof(int));
		ionsfortheoreticalspectraMS1.resize(size);
		for (int i = 0; i < (int)ionsfortheoreticalspectraMS1.size(); i++) {
			if (isCompatibleVersion(fileversionpart1, fileversionpart2, fileversionpart3, 2, 0, 23)) {
				ionsfortheoreticalspectraMS1[i].load(is);
			}
			else {
				// bug before version 2.0.23
				is.read((char *)&ionsfortheoreticalspectraMS1[i], sizeof(cIonType));
			}
		}

		is.read((char *)&size, sizeof(int));
		ionsfortheoreticalspectraMS2.resize(size);
		for (int i = 0; i < (int)ionsfortheoreticalspectraMS2.size(); i++) {
			is.read((char *)&ionsfortheoreticalspectraMS2[i], sizeof(eFragmentIonType));
		}

		is.read((char *)&size, sizeof(int));
		neutrallossesdefinitions.resize(size);
		for (int i = 0; i < (int)neutrallossesdefinitions.size(); i++) {
			neutrallossesdefinitions[i].load(is);
		}

		is.read((char *)&size, sizeof(int));
		originalneutrallossesdefinitions.resize(size);
		for (int i = 0; i < (int)originalneutrallossesdefinitions.size(); i++) {
			originalneutrallossesdefinitions[i].load(is);
		}

		is.read((char *)&size, sizeof(int));
		neutrallossesfortheoreticalspectra.resize(size);
		for (int i = 0; i < (int)neutrallossesfortheoreticalspectra.size(); i++) {
			is.read((char *)&neutrallossesfortheoreticalspectra[i], sizeof(int));
		}

		is.read((char *)&size, sizeof(int));
		originalneutrallossesfortheoreticalspectra.resize(size);
		for (int i = 0; i < (int)originalneutrallossesfortheoreticalspectra.size(); i++) {
			is.read((char *)&originalneutrallossesfortheoreticalspectra[i], sizeof(int));
		}

		is.read((char *)&numberofgeneratedneutrallosses, sizeof(int));

		if (isCompatibleVersion(fileversionpart1, fileversionpart2, fileversionpart3, 2, 0, 34)) {
			is.read((char *)&size, sizeof(int));
			originalelementsdefinitions.resize(size);
			for (int i = 0; i < (int)originalelementsdefinitions.size(); i++) {
				originalelementsdefinitions[i].load(is);
			}

			is.read((char *)&size, sizeof(int));
			originalelementsfortheoreticalspectra.resize(size);
			for (int i = 0; i < (int)originalelementsfortheoreticalspectra.size(); i++) {
				is.read((char *)&originalelementsfortheoreticalspectra[i], sizeof(int));
			}
		}
		else {
			if (mode == compoundsearch) {
				originalelementsdefinitions = originalneutrallossesdefinitions;
				originalelementsfortheoreticalspectra = originalneutrallossesfortheoreticalspectra;

				originalneutrallossesdefinitions.clear();
				originalneutrallossesfortheoreticalspectra.clear();
				maximumcombinedlosses = 0;
			}
			else {
				originalelementsdefinitions.clear();
				originalelementsfortheoreticalspectra.clear();

				pushLossItem(originalelementsdefinitions, "H");
				pushLossItem(originalelementsdefinitions, "C");
				pushLossItem(originalelementsdefinitions, "O");
				pushLossItem(originalelementsdefinitions, "N");
				pushLossItem(originalelementsdefinitions, "S:1");
				pushLossItem(originalelementsdefinitions, "P:1");

				originalelementsfortheoreticalspectra.push_back(0);
				originalelementsfortheoreticalspectra.push_back(1);
				originalelementsfortheoreticalspectra.push_back(2);
				originalelementsfortheoreticalspectra.push_back(3);
			}
		}

		loadStringVector(peakidtodesc, is);
		loadStringVector(isotopeformulaidtodesc, is);

		if (isCompatibleVersion(fileversionpart1, fileversionpart2, fileversionpart3, 2, 0, 21)) {
			loadStringIntMap(pchemresults, is);
		}
		else {
			pchemresults.clear();
		}

		if (isCompatibleVersion(fileversionpart1, fileversionpart2, fileversionpart3, 2, 1, 61)) {
			loadStringIntMap(wikidataresults, is);
		}
		else {
			wikidataresults.clear();
		}

		if (isCompatibleVersion(fileversionpart1, fileversionpart2, fileversionpart3, 2, 1, 117)) {
			loadStringIntMap(airesults, is);
		}
		else {
			airesults.clear();
		}

		is.read((char *)&defaultmaxx, sizeof(int));
		is.read((char *)&defaultmaxy, sizeof(int));
		is.read((char *)&defaultpixelsizex, sizeof(int));
		is.read((char *)&defaultpixelsizey, sizeof(int));
		is.read((char *)&vendor, sizeof(eVendorType));
	}

};


/**
	\brief Register cParameters by Qt.
*/
Q_DECLARE_METATYPE(cParameters);


/**
	\brief An auxiliary comparator for search hints.
*/
bool compareHints(const hintStructure& a, const hintStructure& b);


/**
	\brief Get IDs of spectra in which the theoretical m/z ratio can be found.
	\param mzratio theoretical m/z ratio
	\param experimentalpeaks a sorted vector of hint structures
	\param masserrortolerance m/z error tolerance
	\param hintset output set of spectra IDs
	\param minimumannotationintensityrelative minimum relative intensity of the most intense peak in an isotopic pattern
	\param minimumannotationintensityabsolute minimum absolute intensity of the most intense peak in an isotopic pattern
	\retval true if the theoretical m/z ratio was mathed; false otherwise
*/
bool searchHintSetForDeNovo(double mzratio, vector<hintStructure>& experimentalpeaks, double masserrortolerance, set<int>& hintset, double minimumannotationintensityrelative, unsigned minimumannotationintensityabsolute);



/**
	\brief Get IDs of spectra in which the theoretical m/z ratio can be found.
	\param mzratio theoretical m/z ratio
	\param experimentalpeaks a sorted vector of hint structures
	\param masserrortolerance m/z error tolerance
	\param hintmap the output map, spectrum id and relative intensity
	\param minimumannotationintensityrelative minimum relative intensity of the most intense peak in an isotopic pattern
	\param minimumannotationintensityabsolute minimum absolute intensity of the most intense peak in an isotopic pattern
	\retval true if the theoretical m/z ratio was mathed; false otherwise
*/
bool searchHintMapForDeNovo(double mzratio, vector<hintStructure>& experimentalpeaks, double masserrortolerance, map<int, double>& hintmap, double minimumannotationintensityrelative, unsigned minimumannotationintensityabsolute);


#endif
