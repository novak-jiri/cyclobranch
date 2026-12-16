/**
	\file cPubChemSearchWidget.h
	\brief The implementation of the dialog PubChem search widget.
*/


#ifndef _CPUBCHEMSEARCHWIDGET_H
#define _CPUBCHEMSEARCHWIDGET_H

#include <QWidget>
#include <QDesktopServices>
#include <QToolBar>
#include <QMenuBar>
#include <QMenu>
#include <QUrl>
#include <QFileInfo>
#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QtConcurrent>
#include <QApplication>
#include <QThreadPool>
#include <QTextBrowser>
#include <QMainWindow>
#include <QDialog>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QLineEdit>
#include <QCheckBox>
#include <QPushButton>
#include <QTextDocument>
#include <QMessageBox>

#include "core/utilities.h"


// forward declaration
class QTextBrowser;
class QVBoxLayout;


/**
	\brief The implementation of a find dialog for cPubChemSearchWidget.
*/
class cFindDialogForPubChemSearchWidget : public QDialog
{
	Q_OBJECT

private:

	QWidget* parent;

	QHBoxLayout* searchbox;

	QFormLayout* formlayout;
	QLineEdit* searchline;
	QPushButton* searchbutton;
	QCheckBox* matchcase;
	QCheckBox* matchwholeword;

public:


	/**
		\brief The constructor.
		\param parent pointer to a parent widget
	*/
	cFindDialogForPubChemSearchWidget(QWidget* parent = (QWidget*)0);


	/**
		\brief The destructor.
	*/
	~cFindDialogForPubChemSearchWidget();


private slots:


	void findAll();

};


/**
	\brief The widget representing the PubChem search widget.
*/
class cPubChemSearchWidget : public QMainWindow
{
	Q_OBJECT

public:


	/**
		\brief The constructor.
	*/ 
	cPubChemSearchWidget();


	/**
		\brief The destructor.
	*/ 
	~cPubChemSearchWidget();


	/**
		\brief Find all occurrences of \a str and highlight them.
		\param str search string
		\param opt search options
		\param errormessage if true, an error message in a popup window is shown when no results are matched
	*/
	void findAll(const QString& str, QTextDocument::FindFlags opt = 0, bool errormessage = true);


	/**
		\brief Set the HTML text into the widget.
		\param html string with the HTML text
	*/ 
	void setHTML(string html);


	/**
		\brief Get the HTML text from the widget.
		\retval string HTML string
	*/ 
	string getHTML();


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
		storeString(htmlstring, os);
	}


	/**
		\brief Load the content from an input stream.
		\param is an input stream
	*/ 
	template <typename TIFStream> void load(TIFStream& is) {
		loadString(htmlstring, is);
		textbrowser->setHtml(htmlstring.c_str());
	}


private:

	QWidget* widget;
	QVBoxLayout* layout;
	QTextBrowser* textbrowser;
	string htmlstring;

	QMenuBar* menuBar;
	QMenu* menuFile;
	QMenu* menuFind;
	QMenu* menuHelp;

	QToolBar* toolbarFile;
	QToolBar* toolbarFind;
	QToolBar* toolbarHelp;

	QAction* actionCloseWindow;
	QAction* actionFind;
	QAction* actionPrevious;
	QAction* actionNext;
	QAction* actionHTMLDocumentation;

	cFindDialogForPubChemSearchWidget* finddialog;
	int currentfinditem;


protected:


	/**
		\brief Handle a key press event.
		\param event pointer to QKeyEvent
	*/ 
	void keyPressEvent(QKeyEvent *event);


private slots:


	void openFindDialog();


	void movePrevious();


	void moveNext();


	void closeWindow();


	void showHTMLDocumentation();

};


/**
	\brief The functor used to get the CIDs of compounds with the same molecular formula.
*/
struct cPubChemPUGRESTCIDReader {

	/**
		\brief result_type
	*/
	typedef string result_type;


	/**
		\brief Get the list of CIDs.
		\param formula molecular formula
		\retval string list of CIDs
	*/
	string getCIDList(const string& formula) {
		string url = pubchempugrest.toStdString();
		url += "compound/fastformula/";
		url += formula;
		url += "/cids/txt";

		QNetworkAccessManager networkmanager;
		QNetworkRequest request(QUrl(url.c_str()));
		QNetworkReply *response = networkmanager.get(request);

		QEventLoop loop;
		QObject::connect(response, SIGNAL(finished()), &loop, SLOT(quit()));
		loop.exec();

		string cids = response->readAll().toStdString();

		stringstream errorstream;
		if (cids.empty()) {
			errorstream << "@ERROR" << endl;
			errorstream << "URL: " << url << endl;
			errorstream << "ERROR: " << response->errorString().toStdString() << endl;
			errorstream << endl;
		}

		response->deleteLater();

		if (cids.empty()) {
			return errorstream.str();
		}

		return cids;
	}


	/**
		\brief Get a list of CIDs separated by comma.
		\param cids input list of CIDs
		\param reducedcids output list of CIDs separated by comma
		\param useprefix add the compound:CID prefix
	*/
	void getCommaSeparatedCIDs(string& cids, string& reducedcids, bool useprefix) {
		reducedcids.clear();
		if (cids.find("Status:") == string::npos) {
			istringstream inputstream(cids);
			string line;
			while (getline(inputstream, line)) {
				if (!reducedcids.empty()) {
					reducedcids += ",";
				}
				if (useprefix) {
					reducedcids += "compound:CID";
				}
				reducedcids += line;
			}
		}
	}


	/**
		\brief Attach a list of CIDs.
		\param cids an input list of CIDs
		\param formula formula
		\param formulatocid an input/output map formula to CID
	*/
	void attachCIDs(string& cids, string& formula, multimap<string, string>& formulatocid) {
		if (cids.find("Status:") == string::npos) {
			istringstream inputstream(cids);
			string line;
			while (getline(inputstream, line)) {
				formulatocid.insert(make_pair(formula, line));
			}
		}
	}


	/**
		\brief Get the number of compounds with the same formula.
		\param cids list of CIDs
		\retval int number of CIDs
	*/
	int getNumberOfCIDs(string& cids) {
		int count = 0;
		if (cids.find("Status:") == string::npos) {
			istringstream inputstream(cids);
			string line;
			while (getline(inputstream, line)) {
				count++;
			}
		}
		else {
			if (cids.find("Status: 404") == string::npos) {
				// report error codes 500 (server error), 503 (server busy), etc.
				cout << cids << endl << endl;
			}
		}

		return count;
	}


	/**
		\brief Overloaded operator ().
		\param compound formula
		\retval string list of CIDs
	*/
	string operator()(const string& compound) {
		return getCIDList(compound);
	}
};


/**
	\brief The functor used to get the names of compounds from CID.
*/
struct cPubChemPUGRESTNameReader {

	/**
		\brief result_type
	*/
	typedef string result_type;


	/**
		\brief Get the list of names.
		\param cid CID
		\retval string list of names
	*/
	string getNameList(const string& cid) {
		bool usepost = true;

		string url = pubchempugrest.toStdString();
		url += "compound/cid/";
		if (!usepost) {
			url += cid + "/";
		}
		url += "synonyms/txt";
		//url += "property/Title/txt";

		if (!usepost) {
			// URL too long
			if (url.size() > 4000) {
				return "Status: 414";
			}
		}

		QNetworkAccessManager networkmanager;
		QNetworkRequest request(QUrl(url.c_str()));
		QNetworkReply *response;
		
		if (usepost) {
			QString body = "cid=";
			body += cid.c_str();
			request.setHeader(QNetworkRequest::ContentTypeHeader, "application/x-www-form-urlencoded");
			response = networkmanager.post(request, body.toUtf8());
		}
		else {
			response = networkmanager.get(request);
		}

		QEventLoop loop;
		QObject::connect(response, SIGNAL(finished()), &loop, SLOT(quit()));
		loop.exec();

		string names = response->readAll().toStdString();

		stringstream errorstream;
		if (names.empty()) {
			errorstream << "@ERROR" << endl;
			errorstream << "URL: " << url << endl;
			errorstream << "ERROR: " << response->errorString().toStdString() << endl;
			errorstream << endl;
		}

		response->deleteLater();

		if (names.empty()) {
			return errorstream.str();
		}

		return names;
	}


	/**
		\brief Get the reduced list of names.
		\param names input list of names
		\param reducednames output set of reduced names
	*/
	void getReducedNames(string& names, set<string>& reducednames) {
		if (names.find("Status:") == string::npos) {
			istringstream inputstream(names);
			string line;
			while (getline(inputstream, line)) {
				if (line.find("SCHEMBL") == string::npos) {
					reducednames.insert(line);
				}
			}
			if (reducednames.empty()) {
				reducednames.insert("This item has only SCHEMBL name(s).");
			}
		}
		else {
			if (names.find("Status: 404") == string::npos) {
				// report error codes 500 (server error), 503 (server busy), etc.
				cout << names << endl << endl;
			}
		}
	}


	/**
		\brief Overloaded operator ().
		\param cid CID
		\retval string list of names
	*/
	string operator()(const string& cid) {
		if (cid.empty()) {
			return "";
		}
		return getNameList(cid);
	}
};


/**
	\brief The functor used to get CIDs from molecular formulas.
*/
struct cPubChemRDFRESTCIDReader {

	/**
		\brief result_type
	*/
	typedef string result_type;


	/**
		\brief Get the list of CIDs.
		\param formulas a list of molecular formulas in the format %22CxHy%22,%22CxHy%22
		\retval string list of CIDs
	*/
	string getCIDList(const string& formulas) {
		string query = "graph=compound&object=";
		query += formulas;
		query += "&pred=vocab:molecular_formula&format=csv&limit=10000";

		//cout << query << endl;

		QNetworkAccessManager networkmanager;
		QNetworkRequest request;
		QNetworkReply* response;

		QString body = query.c_str();
		request.setHeader(QNetworkRequest::ContentTypeHeader, "application/x-www-form-urlencoded");
		request.setUrl(QUrl(pubchemrdfrest));
		response = networkmanager.post(request, body.toUtf8());

		QEventLoop loop;
		QObject::connect(response, SIGNAL(finished()), &loop, SLOT(quit()));
		loop.exec();

		stringstream errorstream;
		if (response->error() != QNetworkReply::NoError) {
			errorstream << "Error: " << response->errorString().toStdString();
			errorstream << "<br>" << pubchemrdfrest.toStdString() << "?" << query << endl;
			response->deleteLater();
			return errorstream.str();
		}

		int status = response->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
		if (status < 200 || status >= 300) {
			errorstream << "Error: " << status << " " << response->readAll().toStdString();
			errorstream << "<br>" << pubchemrdfrest.toStdString() << "?" << query << endl;
			response->deleteLater();
			return errorstream.str();
		}

		string cids = response->readAll().toStdString();

		response->deleteLater();

		return cids;
	}


	/**
		\brief Get the reduced list of CIDs.
		\param cids input list of CIDs
		\param reducedcids output multimap of reduced cids
	*/
	void getReducedCIDs(string& cids, multimap<string, string>& reducedcids) {
		// important note: the keyword "object" is not present in the csv header if only one CID is searched
		if (cids.find("\"subject\"") != string::npos) {
			string tmps1, tmps2;
			size_t commapos;

			istringstream inputstream(cids);
			string line;
			getline(inputstream, line);
			while (getline(inputstream, line)) {
				if (!line.empty()) {
					commapos = line.find(',');
					if (commapos != string::npos) {
						tmps1 = line.substr(1, commapos - 2);
						tmps2 = line.substr(commapos + 2);
						tmps2 = tmps2.substr(0, tmps2.size() - 1);
						reducedcids.insert(std::pair<string, string>(tmps2, tmps1));
					}
				}
			}
		}
	}


	/**
		\brief Overloaded operator ().
		\param formulas an input list of molecular formulas
		\retval string an output list of names
	*/
	string operator()(const string& formulas) {
		if (formulas.empty()) {
			return "";
		}
		return getCIDList(formulas);
	}
};


/**
	\brief The functor used to get the URIs of taxons from CIDs.
*/
struct cPubChemRDFRESTTaxonReader {

	/**
		\brief result_type
	*/
	typedef string result_type;


	/**
		\brief Get the list of taxons.
		\param cids CID
		\retval string list of taxons
	*/
	string getTaxonList(const string& cids) {
		string query = "graph=compound&subject=";
		query += cids;
		query += "&pred=obo:RO_0002162&format=csv&limit=10000";

		//cout << query << endl;

		QNetworkAccessManager networkmanager;
		QNetworkRequest request;
		QNetworkReply* response;

		QString body = query.c_str();
		request.setHeader(QNetworkRequest::ContentTypeHeader, "application/x-www-form-urlencoded");
		request.setUrl(QUrl(pubchemrdfrest));
		response = networkmanager.post(request, body.toUtf8());

		QEventLoop loop;
		QObject::connect(response, SIGNAL(finished()), &loop, SLOT(quit()));
		loop.exec();

		stringstream errorstream;
		if (response->error() != QNetworkReply::NoError) {
			errorstream << "Error: " << response->errorString().toStdString();
			errorstream << "<br>" << pubchemrdfrest.toStdString() << "?" << query << endl;
			response->deleteLater();
			return errorstream.str();
		}

		int status = response->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
		if (status < 200 || status >= 300) {
			errorstream << "Error: " << status << " " << response->readAll().toStdString();
			errorstream << "<br>" << pubchemrdfrest.toStdString() << "?" << query << endl;
			response->deleteLater();
			return errorstream.str();
		}

		string taxons = response->readAll().toStdString();

		response->deleteLater();

		return taxons;
	}


	/**
		\brief Get the reduced list of taxons.
		\param taxons input list of taxons
		\param reducedtaxons output multimap of reduced taxons
	*/
	void getReducedTaxons(string& taxons, multimap<string, string>& reducedtaxons) {
		// important note: the keyword "subject" is not present in the csv header if only one CID is searched
		if (taxons.find("\"object\"") != string::npos) {
			string tmps1, tmps2;
			size_t commapos;

			istringstream inputstream(taxons);
			string line;
			getline(inputstream, line);
			while (getline(inputstream, line)) {
				if (!line.empty()) {
					commapos = line.find(',');
					if (commapos != string::npos) {
						tmps1 = line.substr(1, commapos - 2);
						tmps2 = line.substr(commapos + 2);
						tmps2 = tmps2.substr(0, tmps2.size() - 1);
						reducedtaxons.insert(std::pair<string, string>(tmps1, tmps2));
					}
				}
			}
		}
	}


	/**
		\brief Overloaded operator ().
		\param cids CIDs
		\retval string list of taxons
	*/
	string operator()(const string& cids) {
		if (cids.empty()) {
			return "";
		}
		return getTaxonList(cids);
	}
};


/**
	\brief The functor used to get the names of taxons from taxon IDs.
*/
struct cPubChemRDFRESTTaxonNameReader {

	/**
		\brief result_type
	*/
	typedef string result_type;


	/**
		\brief Get the list of taxons.
		\param taxonids taxon IDs
		\retval string list of taxons
	*/
	string getTaxonList(const string& taxonids) {
		string query = "graph=taxonomy&subject=";
		query += taxonids;
		query += "&pred=skos:prefLabel&format=csv&limit=10000";

		//cout << query << endl;

		QNetworkAccessManager networkmanager;
		QNetworkRequest request;
		QNetworkReply* response;

		QString body = query.c_str();
		request.setHeader(QNetworkRequest::ContentTypeHeader, "application/x-www-form-urlencoded");
		request.setUrl(QUrl(pubchemrdfrest));
		response = networkmanager.post(request, body.toUtf8());

		QEventLoop loop;
		QObject::connect(response, SIGNAL(finished()), &loop, SLOT(quit()));
		loop.exec();

		stringstream errorstream;
		if (response->error() != QNetworkReply::NoError) {
			errorstream << "Error: " << response->errorString().toStdString();
			errorstream << "<br>" << pubchemrdfrest.toStdString() << "?" << query << endl;
			response->deleteLater();
			return errorstream.str();
		}

		int status = response->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
		if (status < 200 || status >= 300) {
			errorstream << "Error: " << status << " " << response->readAll().toStdString();
			errorstream << "<br>" << pubchemrdfrest.toStdString() << "?" << query << endl;
			response->deleteLater();
			return errorstream.str();
		}

		string taxons = response->readAll().toStdString();

		response->deleteLater();

		return taxons;
	}


	/**
		\brief Get the reduced list of taxons.
		\param taxons input list of taxons
		\param reducedtaxons output multimap of reduced taxons
	*/
	void getReducedTaxons(string& taxons, multimap<string, string>& reducedtaxons) {
		// important note: the keyword "subject" is not present in the csv header if only one CID is searched
		if (taxons.find("\"object\"") != string::npos) {
			string tmps1, tmps2;
			size_t commapos;

			istringstream inputstream(taxons);
			string line;
			getline(inputstream, line);
			while (getline(inputstream, line)) {
				if (!line.empty()) {
					commapos = line.find(',');
					if (commapos != string::npos) {
						tmps1 = line.substr(1, commapos - 2);
						tmps2 = line.substr(commapos + 2);
						tmps2 = tmps2.substr(0, tmps2.size() - 1);
						reducedtaxons.insert(std::pair<string, string>(tmps1, tmps2));
					}
				}
			}
		}
	}


	/**
		\brief Overloaded operator ().
		\param ids IDs
		\retval string list of taxons
	*/
	string operator()(const string& ids) {
		if (ids.empty()) {
			return "";
		}
		return getTaxonList(ids);
	}
};


/**
	\brief The functor used to get the names of compounds from CIDs.
*/
struct cPubChemRDFRESTNameReader {

	/**
		\brief result_type
	*/
	typedef string result_type;


	/**
		\brief Get the list of names.
		\param cids CIDs
		\retval string list of names
	*/
	string getNameList(const string& cids) {
		string query = "graph=compound&subject=";
		query += cids;
		query += "&pred=skos:prefLabel&format=csv&limit=10000";

		//cout << query << endl;

		QNetworkAccessManager networkmanager;
		QNetworkRequest request;
		QNetworkReply* response;

		QString body = query.c_str();
		request.setHeader(QNetworkRequest::ContentTypeHeader, "application/x-www-form-urlencoded");
		request.setUrl(QUrl(pubchemrdfrest));
		response = networkmanager.post(request, body.toUtf8());

		QEventLoop loop;
		QObject::connect(response, SIGNAL(finished()), &loop, SLOT(quit()));
		loop.exec();

		stringstream errorstream;
		if (response->error() != QNetworkReply::NoError) {
			errorstream << "Error: " << response->errorString().toStdString();
			errorstream << "<br>" << pubchemrdfrest.toStdString() << "?" << query << endl;
			response->deleteLater();
			return errorstream.str();
		}

		int status = response->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
		if (status < 200 || status >= 300) {
			errorstream << "Error: " << status << " " << response->readAll().toStdString();
			errorstream << "<br>" << pubchemrdfrest.toStdString() << "?" << query << endl;
			response->deleteLater();
			return errorstream.str();
		}

		string names = response->readAll().toStdString();

		response->deleteLater();

		return names;
	}


	/**
		\brief Get the reduced list of names.
		\param names input list of names
		\param reducednames output multimap of reduced names
	*/
	void getReducedNames(string& names, multimap<string, string>& reducednames) {
		// important note: the keyword "subject" is not present in the csv header if only one CID is searched
		if (names.find("\"object\"") != string::npos) {
			string tmps1, tmps2;
			size_t commapos;

			istringstream inputstream(names);
			string line;
			getline(inputstream, line);
			while (getline(inputstream, line)) {
				if (!line.empty()) {
					commapos = line.find(',');
					if (commapos != string::npos) {
						tmps1 = line.substr(1, commapos - 2);
						tmps2 = line.substr(commapos + 2);
						tmps2 = tmps2.substr(0, tmps2.size() - 1);
						reducednames.insert(std::pair<string, string>(tmps1, tmps2));
					}
				}
			}
		}
	}


	/**
		\brief Overloaded operator ().
		\param cids CIDs
		\retval string list of names
	*/
	string operator()(const string& cids) {
		if (cids.empty()) {
			return "";
		}
		return getNameList(cids);
	}
};


/**
	\brief The functor used to get the URIs of references associated with CIDs.
*/
struct cPubChemRDFRESTReferenceReader {

	/**
		\brief result_type
	*/
	typedef string result_type;


	/**
		\brief Get the list of references.
		\param cids CID
		\retval string list of references
	*/
	string getReferenceList(const string& cids) {
		string query = "graph=reference&pred=vocab:discussesAsDerivedByTextMining&object=";
		query += cids;
		query += "&format=csv&limit=10000";

		//cout << query << endl;

		QNetworkAccessManager networkmanager;
		QNetworkRequest request;
		QNetworkReply* response;

		QString body = query.c_str();
		request.setHeader(QNetworkRequest::ContentTypeHeader, "application/x-www-form-urlencoded");
		request.setUrl(QUrl(pubchemrdfrest));
		response = networkmanager.post(request, body.toUtf8());

		QEventLoop loop;
		QObject::connect(response, SIGNAL(finished()), &loop, SLOT(quit()));
		loop.exec();

		stringstream errorstream;
		if (response->error() != QNetworkReply::NoError) {
			errorstream << "Error: " << response->errorString().toStdString();
			errorstream << "<br>" << pubchemrdfrest.toStdString() << "?" << query << endl;
			response->deleteLater();
			return errorstream.str();
		}

		int status = response->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
		if (status < 200 || status >= 300) {
			errorstream << "Error: " << status << " " << response->readAll().toStdString();
			errorstream << "<br>" << pubchemrdfrest.toStdString() << "?" << query << endl;
			response->deleteLater();
			return errorstream.str();
		}

		string references = response->readAll().toStdString();

		response->deleteLater();

		return references;
	}


	/**
		\brief Get the reduced list of references.
		\param references input list of references
		\param reducedreferences output multimap of reduced references
	*/
	void getReducedReferences(string& references, multimap<string, string>& reducedreferences) {
		// important note: the keyword "object" is not present in the csv header if only one CID is searched
		if (references.find("\"subject\"") != string::npos) {
			string tmps1, tmps2;
			size_t commapos;

			istringstream inputstream(references);
			string line;
			getline(inputstream, line);
			while (getline(inputstream, line)) {
				if (!line.empty()) {
					commapos = line.find(',');
					if (commapos != string::npos) {
						tmps1 = line.substr(1, commapos - 2);
						tmps2 = line.substr(commapos + 2);
						tmps2 = tmps2.substr(0, tmps2.size() - 1);
						reducedreferences.insert(std::pair<string, string>(tmps2, tmps1));
					}
				}
			}
		}
	}


	/**
		\brief Overloaded operator ().
		\param cids CIDs
		\retval string list of references
	*/
	string operator()(const string& cids) {
		if (cids.empty()) {
			return "";
		}
		return getReferenceList(cids);
	}
};


/**
	\brief The functor used to get the reference titles from reference IDs.
*/
struct cPubChemRDFRESTReferenceTitleReader {

	/**
		\brief result_type
	*/
	typedef string result_type;


	/**
		\brief Get the list of references.
		\param referenceids reference IDs
		\retval string list of references
	*/
	string getReferenceList(const string& referenceids) {
		string query = "graph=reference&subject=";
		query += referenceids;
		query += "&pred=dcterms:title&format=csv&limit=10000";

		//cout << query << endl;

		QNetworkAccessManager networkmanager;
		QNetworkRequest request;
		QNetworkReply* response;

		QString body = query.c_str();
		request.setHeader(QNetworkRequest::ContentTypeHeader, "application/x-www-form-urlencoded");
		request.setUrl(QUrl(pubchemrdfrest));
		response = networkmanager.post(request, body.toUtf8());

		QEventLoop loop;
		QObject::connect(response, SIGNAL(finished()), &loop, SLOT(quit()));
		loop.exec();

		stringstream errorstream;
		if (response->error() != QNetworkReply::NoError) {
			errorstream << "Error: " << response->errorString().toStdString();
			errorstream << "<br>" << pubchemrdfrest.toStdString() << "?" << query << endl;
			response->deleteLater();
			return errorstream.str();
		}

		int status = response->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
		if (status < 200 || status >= 300) {
			errorstream << "Error: " << status << " " << response->readAll().toStdString();
			errorstream << "<br>" << pubchemrdfrest.toStdString() << "?" << query << endl;
			response->deleteLater();
			return errorstream.str();
		}

		string references = response->readAll().toStdString();

		response->deleteLater();

		return references;
	}


	/**
		\brief Get the reduced list of references.
		\param references input list of references
		\param reducedreferences output multimap of reduced references
	*/
	void getReducedReferences(string& references, multimap<string, string>& reducedreferences) {
		// important note: the keyword "subject" is not present in the csv header if only one CID is searched
		if (references.find("\"object\"") != string::npos) {
			string tmps1, tmps2;
			size_t commapos;

			istringstream inputstream(references);
			string line;
			getline(inputstream, line);
			while (getline(inputstream, line)) {
				if (!line.empty()) {
					commapos = line.find(',');
					if (commapos != string::npos) {
						tmps1 = line.substr(1, commapos - 2);
						tmps2 = line.substr(commapos + 2);
						tmps2 = tmps2.substr(0, tmps2.size() - 1);
						reducedreferences.insert(std::pair<string, string>(tmps1, tmps2));
					}
				}
			}
		}
	}


	/**
		\brief Overloaded operator ().
		\param ids IDs
		\retval string list of references
	*/
	string operator()(const string& ids) {
		if (ids.empty()) {
			return "";
		}
		return getReferenceList(ids);
	}
};


/**
	\brief An auxiliary row info structure.
*/
struct cRowItemInfo {

	/**
		\brief Identification ID.
	*/
	int id;


	/**
		\brief Theoretical m/z.
	*/
	double theoreticalmz;


	/**
		\brief Experimental intensity.
	*/
	double experimentalint;


	/**
		\brief Ion type.
	*/
	string iontype;

};

#endif

