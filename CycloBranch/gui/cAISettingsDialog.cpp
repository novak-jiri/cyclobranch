#include "gui/cAISettingsDialog.h"


cAISettingsDialog::cAISettingsDialog(cGlobalPreferences* globalpreferences, QWidget* parent) : QDialog(parent) {
	this->globalpreferences = globalpreferences;
	this->parent = parent;

	querytype = new QComboBox();
	querytype->setToolTip("Select the query type.");
	querytype->setSizeAdjustPolicy(QComboBox::AdjustToContents);
	querytype->addItem("Compound Names");
	querytype->addItem("Producing Organisms");
	querytype->addItem("Biological Function");

	provider = new QComboBox();
	provider->setToolTip("Select the provider.");
	provider->setSizeAdjustPolicy(QComboBox::AdjustToContents);
	provider->addItem("OpenRouter");
	provider->addItem("Groq");
	provider->addItem("Google");
	provider->addItem("OpenAI");
	//provider->addItem("Enter response manually");

	endpoint = new QLineEdit();
	endpoint->setToolTip("Enter the API endpoint URL.");

	key = new QLineEdit();
	key->setToolTip("Enter the API endpoint URL.");

	model = new QLineEdit();
	model->setToolTip("Enter the model name.");

	modelbutton = new QPushButton("Select");
	connect(modelbutton, SIGNAL(released()), this, SLOT(selectModel()));

	modellayout = new QHBoxLayout();
	modellayout->setContentsMargins(0, 0, 0, 0);
	modellayout->addWidget(model, 1);
	modellayout->addWidget(modelbutton, 0);

	modelwidget = new QWidget();
	modelwidget->setLayout(modellayout);

	prompt = new QTextEdit();
	prompt->setMinimumSize(800, 300);
	prompt->setToolTip("Prompt.");
	prompt->setStyleSheet("QTextEdit { border: 1px solid white; }");

	response = new QTextEdit();
	response->setMinimumSize(800, 300);
	response->setToolTip("Response.");
	response->setStyleSheet("QTextEdit { border: 1px solid white; }");

	buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);

	connect(buttons, SIGNAL(accepted()), this, SLOT(accept()));
	connect(buttons, SIGNAL(rejected()), this, SLOT(reject()));

	connect(provider, SIGNAL(currentIndexChanged(int)), this, SLOT(setEndPoint(int)));
	connect(querytype, SIGNAL(currentIndexChanged(int)), this, SLOT(setPrompt(int)));

	formlayout = new QFormLayout();
	formlayout->addRow("Search for: ", querytype);
	formlayout->addRow("Provider: ", provider);
	//formlayout->addRow("API Endpoint: ", endpoint);
	//formlayout->addRow("API Key: ", key);
	formlayout->addRow("Model: ", modelwidget);
	formlayout->addRow("Prompt: ", prompt);
	//formlayout->addRow("Response: ", response);

	mainlayout = new QVBoxLayout();
	mainlayout->addLayout(formlayout);
	mainlayout->addWidget(buttons);

	formulas.clear();

	setLayout(mainlayout);

	resize(800, 500);

	setEndPoint(provider->currentIndex());

	openroutermodels.clear();
	groqmodels.clear();
	googlemodels.clear();
	openaimodels.clear();
}


cAISettingsDialog::~cAISettingsDialog() {
	delete querytype;
	delete provider;
	delete endpoint;
	delete key;

	delete model;
	delete modelbutton;
	delete modellayout;
	delete modelwidget;

	delete prompt;
	delete response;

	delete formlayout;

	delete buttons;

	delete mainlayout;
}


int cAISettingsDialog::getQueryType() {
	return querytype->currentIndex();
}


eProvider cAISettingsDialog::getProvider() {
	return (eProvider)provider->currentIndex();
}


string cAISettingsDialog::getEndpoint() {
	return endpoint->text().toStdString();
}


string cAISettingsDialog::getKey() {
	return key->text().toStdString();
}


string cAISettingsDialog::getModel() {
	return model->text().toStdString();
}


string cAISettingsDialog::getPrompt() {
	return prompt->toPlainText().toStdString();
}


string cAISettingsDialog::getManualResponse() {
	return response->toPlainText().toStdString();
}


void cAISettingsDialog::setFormulas(set<string>& formulas) {
	if (this->formulas != formulas) {
		this->formulas = formulas;
		setPrompt(querytype->currentIndex());
	}
}


void cAISettingsDialog::applyGlobalPreferences() {
	if (globalpreferences) {
		setEndPoint(provider->currentIndex());
		setPrompt(querytype->currentIndex());
	}
}


void cAISettingsDialog::accept() {
	if (endpoint->text().isEmpty() && ((eProvider)provider->currentIndex() != manual)) {
		QMessageBox msgBox;
		QString errstr = "API endpoint is empty !";
		msgBox.setText(errstr);
		msgBox.exec();

		return;
	}

	if (key->text().isEmpty() && ((eProvider)provider->currentIndex() != manual)) {
		QMessageBox msgBox;
		QString errstr = "API key is empty !";
		msgBox.setText(errstr);
		msgBox.exec();

		return;
	}

	if ((model->text().isEmpty()) && ((eProvider)provider->currentIndex() != google) && ((eProvider)provider->currentIndex() != manual)) {
		QMessageBox msgBox;
		QString errstr = "Model is empty !";
		msgBox.setText(errstr);
		msgBox.exec();

		return;
	}

	if (response->toPlainText().isEmpty() && ((eProvider)provider->currentIndex() == manual)) {
		QMessageBox msgBox;
		QString errstr = "Please, enter the model response manually !";
		msgBox.setText(errstr);
		msgBox.exec();

		return;
	}

	QDialog::accept();
}


void cAISettingsDialog::reject() {
	QDialog::reject();
}


void cAISettingsDialog::setEndPoint(int index) {
	if (!globalpreferences) {
		return;
	}

	switch ((eProvider)index) {
		case openrouter:
			endpoint->setText(globalpreferences->openrouterapiendpoint);
			key->setText(globalpreferences->openrouterkey);
			model->setText(globalpreferences->openroutermodel);
			response->setText("");

			endpoint->setEnabled(true);
			key->setEnabled(true);
			model->setEnabled(true);
			modelbutton->setEnabled(true);
			response->setEnabled(false);
			break;
		case groq:
			endpoint->setText(globalpreferences->groqapiendpoint);
			key->setText(globalpreferences->groqkey);
			model->setText(globalpreferences->groqmodel);
			response->setText("");

			endpoint->setEnabled(true);
			key->setEnabled(true);
			model->setEnabled(true);
			modelbutton->setEnabled(true);
			response->setEnabled(false);
			break;
		case google:
			endpoint->setText(globalpreferences->googleapiendpoint);
			key->setText(globalpreferences->googlekey);
			model->setText(globalpreferences->googlemodel);
			response->setText("");

			endpoint->setEnabled(true);
			key->setEnabled(true);
			model->setEnabled(true);
			modelbutton->setEnabled(true);
			response->setEnabled(false);
			break;
		case openai:
			endpoint->setText(globalpreferences->openaiapiendpoint);
			key->setText(globalpreferences->openaikey);
			model->setText(globalpreferences->openaimodel);
			response->setText("");

			endpoint->setEnabled(true);
			key->setEnabled(true);
			model->setEnabled(true);
			modelbutton->setEnabled(true);
			response->setEnabled(false);
			break;
		case manual:
			endpoint->setText("");
			key->setText("");
			model->setText("");
			response->setText("");

			endpoint->setEnabled(false);
			key->setEnabled(false);
			model->setEnabled(false);
			modelbutton->setEnabled(false);
			response->setEnabled(true);
			break;
		default:
			endpoint->setText("");
			key->setText("");
			model->setText("");
			response->setText("");

			endpoint->setEnabled(true);
			key->setEnabled(true);
			model->setEnabled(true);
			modelbutton->setEnabled(false);
			response->setEnabled(false);
			break;
	}
}


void cAISettingsDialog::setPrompt(int index) {
	if (!globalpreferences) {
		return;
	}

	string systemprompt;

	switch (index) {
		case 0:
			//systemprompt += "You are a chemist identifying compound names from molecular formulas.\n";

			//systemprompt += "Respond ONLY with plain text. No markdown.\n";
			//systemprompt += "Output one line per unique formula-URL-name combination in the format:\n";
			//systemprompt += "molecular_formula;URL;compound_name\n";
			//systemprompt += "Rules:\n";
			//systemprompt += "Include all reported names/synonyms as separate lines.\n";
			//systemprompt += "If multiple reliable sources exist, output separate lines for each source.\n";
			//systemprompt += "Omit entries for which no compound name can be found. Do not output lines containing UNKNOWN as the compound name.\n";
			//systemprompt += "Use UNKNOWN only if the URL cannot be determined for an otherwise identified compound.\n";
			//systemprompt += "Search all relevant sources and do not hallucinate.\n";
			//systemprompt += "Do not merge values into comma-separated lists.\n";

			systemprompt += globalpreferences->namesprompt.toStdString();
			systemprompt += "\n";
			break;
		case 1:
			//systemprompt += "You are a microbiologist identifying producing organisms from molecular formulas.\n";

			//systemprompt += "Respond ONLY with plain text. No markdown.\n";
			//systemprompt += "Output one line per unique formula-URL-producing_organism combination in the format:\n";
			//systemprompt += "molecular_formula;URL;producing_organism\n";
			//systemprompt += "Rules:\n";
			//systemprompt += "Include ONLY organisms explicitly reported as producers of the compound.\n";
			//systemprompt += "Use the most specific designation available (strain > species > genus), including strain identifiers when reported.\n";
			//systemprompt += "If multiple producers or reliable sources exist, output separate lines.\n";
			//systemprompt += "Omit entries for which no producing organism can be found. Do not output lines containing UNKNOWN as the organism name.\n";
			//systemprompt += "Use UNKNOWN only if the URL cannot be determined for an otherwise identified producing organism.\n";
			//systemprompt += "Search all relevant sources and do not hallucinate.\n";
			//systemprompt += "Do not merge values into comma-separated lists.\n";

			systemprompt += globalpreferences->organismsprompt.toStdString();
			systemprompt += "\n";
			break;
		case 2:
			//systemprompt += "You are a microbiologist identifying biological functions of compounds from molecular formulas.\n";

			//systemprompt += "Respond ONLY with plain text. No markdown.\n";
			//systemprompt += "Output one line per unique formula-URL-biological_function combination in the format:\n";
			//systemprompt += "molecular_formula;URL;biological_function\n";
			//systemprompt += "Rules:\n";
			//systemprompt += "Include ONLY biological functions explicitly reported by the source for the compound.\n";
			//systemprompt += "If multiple functions or reliable sources exist, output separate lines.\n";
			//systemprompt += "Omit entries for which no biological function can be found. Do not output lines containing UNKNOWN as the biological function.\n";
			//systemprompt += "Use UNKNOWN only if the URL cannot be determined for an otherwise identified function.\n";
			//systemprompt += "Search all relevant sources and do not hallucinate.\n";
			//systemprompt += "Do not merge values into comma-separated lists.\n";

			systemprompt += globalpreferences->biologicalfunctionprompt.toStdString();
			systemprompt += "\n";
			break;
		default:
			break;
	}

	//systemprompt += "Input list of molecular formulas:\n";

	for (auto& it : formulas) {
		systemprompt += it;
		systemprompt += "\n";
	}

	prompt->setPlainText(systemprompt.c_str());
}


void cAISettingsDialog::selectModel() {
	if (!globalpreferences) {
		return;
	}

	eProvider prov = (eProvider)provider->currentIndex();

	if (prov == manual) {
		return;
	}

	if (((prov == openrouter) && (openroutermodels.empty())) 
		|| ((prov == groq) && (groqmodels.empty())) 
		|| ((prov == google) && (googlemodels.empty())) 
		|| ((prov == openai) && (openaimodels.empty()))) {

		QUrl url;
		QNetworkAccessManager manager;

		switch (prov) {
			case openrouter:
				url.setUrl("https://openrouter.ai/api/v1/models?sort=pricing-low-to-high");
				break;
			case groq:
				url.setUrl("https://api.groq.com/openai/v1/models");
				break;
			case google:
				url.setUrl("https://generativelanguage.googleapis.com/v1beta/models");
				break;
			case openai:
				url.setUrl("https://api.openai.com/v1/models");
				break;
			case manual:
				break;
			default:
				break;
		}

		QNetworkRequest request(url);
		//request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

		QProgressDialog* progress;
		cEventFilter filter;

		progress = new QProgressDialog("Loading model list...", "Cancel", 0, 100, this);
		progress->setMinimumWidth(250);
		progress->installEventFilter(&filter);
		progress->setMinimumDuration(0);
		progress->setWindowModality(Qt::ApplicationModal);
		progress->setValue(10);

		QNetworkReply* response;
		QEventLoop loop;

		switch (prov) {
			case openrouter:
				// no authentication required
				response = manager.get(request);
				break;
			case groq:
				request.setRawHeader("Authorization", QString("Bearer %1").arg(globalpreferences->groqkey).toUtf8());
				response = manager.get(request);
				break;
			case google:
				request.setRawHeader("x-goog-api-key", QString("%1").arg(globalpreferences->googlekey).toUtf8());
				response = manager.get(request);
				break;
			case openai:
				request.setRawHeader("Authorization", QString("Bearer %1").arg(globalpreferences->openaikey).toUtf8());
				response = manager.get(request);
				break;
			case manual:
				break;
			default:
				break;
		}

		QObject::connect(response, SIGNAL(finished()), &loop, SLOT(quit()));
		QObject::connect(progress, SIGNAL(canceled()), &loop, SLOT(quit()));
		loop.exec();

		if (progress->wasCanceled()) {
			delete progress;
			return;
		}

		if (response->error() == QNetworkReply::NoError) {
			
			QByteArray responseData;
			QJsonDocument jsonResponse;
			QJsonObject obj;
			QJsonArray jsonarray;

			QJsonObject model;

			QString id;
			QString name;
			QString tmp;
			
			responseData = response->readAll();
			jsonResponse = QJsonDocument::fromJson(responseData);
			obj = jsonResponse.object();

			switch (prov) {
				case openrouter:
					jsonarray = obj["data"].toArray();
					break;
				case groq:
					jsonarray = obj["data"].toArray();
					break;
				case google:
					jsonarray = obj["models"].toArray();
					break;
				case openai:
					jsonarray = obj["data"].toArray();
					break;
				case manual:
					break;
				default:
					break;
			}
			
			for (const QJsonValue& val : jsonarray) {

				model = val.toObject();

				switch (prov) {
					case openrouter:
						id = model["id"].toString();
						name = model["name"].toString();
						tmp = id + ", " + name;

						openroutermodels << tmp;
						break;
					case groq:
						id = model["id"].toString();
						name = model["name"].toString();
						tmp = id + ", " + name;

						groqmodels << tmp;
						break;
					case google:
						id = model["name"].toString();
						name = model["displayName"].toString();
						tmp = id + ", " + name;

						googlemodels << tmp;
						break;
					case openai:
						id = model["id"].toString();

						openaimodels << id;
						break;
					case manual:
						break;
					default:
						break;
				}

				//cout << id.toStdString() << " " << name.toStdString() << endl;
			}

			//cout << QJsonDocument(obj).toJson().toStdString() << endl << endl;

		}
		else {
			cout << "Error: " << response->errorString().toStdString() << endl;
		}

		progress->setValue(100);

		response->deleteLater();

		delete progress;

	}

	bool ok;
	QString item;

	switch (prov) {
		case openrouter:
			item = QInputDialog::getItem(this, tr("Select model..."), tr("Select model:"), openroutermodels, 0, false, &ok);
			break;
		case groq:
			item = QInputDialog::getItem(this, tr("Select model..."), tr("Select model:"), groqmodels, 0, false, &ok);
			break;
		case google:
			item = QInputDialog::getItem(this, tr("Select model..."), tr("Select model:"), googlemodels, 0, false, &ok);
			break;
		case openai:
			item = QInputDialog::getItem(this, tr("Select model..."), tr("Select model:"), openaimodels, 0, false, &ok);
			break;
		case manual:
			break;
		default:
			break;
	}

	if (ok && !item.isEmpty()) {

		if (prov == openai) {
			model->setText(item);
		}
		else {
			string itemstr = item.toStdString();
			size_t pos;

			pos = itemstr.find(',');
			if (pos != string::npos) {
				itemstr = itemstr.substr(0, pos);
				model->setText(itemstr.c_str());
			}
			else {
				model->setText("");
			}
		}

	}

}

