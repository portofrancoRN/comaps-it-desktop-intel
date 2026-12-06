#include "qt/create_feature_dialog.hpp"

#include "editor/new_feature_categories.hpp"

#include "indexer/classificator.hpp"
#include "indexer/categories_holder.hpp"

#include "platform/preferred_languages.hpp"

#include <QtCore/QString>
#include <QtWidgets/QAbstractButton>
#include <QtWidgets/QDialogButtonBox>
#include <QtWidgets/QListWidget>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QVBoxLayout>

#include <algorithm>
#include <set>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>

namespace
{
std::string CapitalizeFirstUtf8(std::string const & s)
{
if (s.empty())
return s;
QString qs = QString::fromStdString(s).trimmed();
if (qs.isEmpty())
return s;
qs[0] = qs[0].toUpper();
return qs.toStdString();
}

std::string TranslateToken(std::string const & tok)
{
static std::unordered_map<std::string, std::string> const kTokens = {
{"amenity", "Servizio"},
{"shop", "Negozio"},
{"tourism", "Turismo"},
{"attraction", "Attrazione"},
{"historic", "Storico"},
{"leisure", "Tempo libero"},
{"sport", "Sport"},
{"office", "Ufficio"},
{"craft", "Artigianato"},
{"healthcare", "Sanità"},
{"emergency", "Emergenza"},
{"man_made", "Struttura"},
{"natural", "Natura"},
{"building", "Edificio"},
{"place", "Luogo"},
{"public_transport", "Trasporto pubblico"},
{"railway", "Ferrovia"},
{"aeroway", "Aeroporto"},
{"waterway", "Corso d'acqua"},
{"highway", "Strada"},
{"landuse", "Uso del suolo"},
{"boundary", "Confine"},
{"social_facility", "Struttura sociale"},
{"club", "Club"},
{"guardhouse", "Corpo di guardia / Guardiola"},
{"allotments", "Orti urbani"},
{"amateur_radio", "Radioamatori"},
{"art", "Arte"},
{"automobile", "Automobilistico"},
{"board_games", "Giochi da tavolo"},
{"cadet", "Cadetti"},
{"computer", "Informatica"},
{"culture", "Cultura"},
{"dog", "Cinofilo"},
{"fraternity", "Confraternita"},
{"freemasonry", "Massoneria"},
{"game", "Giochi"},
{"gardening", "Giardinaggio"},
{"history", "Storia"},
{"hunting", "Caccia"},
{"model_railway", "Modellismo ferroviario"},
{"motorcycle", "Motociclistico"},
{"music", "Musica"},
{"religion", "Religioso"},
{"scout", "Scout"},
{"social", "Ricreativo / Sociale"},
{"student", "Studentesco"},
{"surf_life_saving", "Salvataggio in mare"},
{"theatre", "Teatro"},
{"veterans", "Veterani"},
{"youth", "Giovanile"},
{"youth_movement", "Movimento giovanile"},
{"dojo", "Dojo"},
{"security", "Sicurezza"},
{"swimming", "Nuoto"},
{"swimming_pool", "Piscina"},
{"water_slide", "Scivolo acquatico"},
{"sports_centre", "Centro sportivo"},
{"fitness_centre", "Palestra"},
{"playground", "Parco giochi"},
{"park", "Parco"},
{"garden", "Giardino"},
{"museum", "Museo"},
{"gallery", "Galleria"},
{"cinema", "Cinema"},
{"restaurant", "Ristorante"},
{"cafe", "Bar / Caffetteria"},
{"bar", "Bar"},
{"pub", "Pub"},
{"fast_food", "Fast food"},
{"ice_cream", "Gelateria"},
{"bakery", "Panificio"},
{"butcher", "Macelleria"},
{"greengrocer", "Ortofrutta"},
{"supermarket", "Supermercato"},
{"convenience", "Minimarket"},
{"clothes", "Abbigliamento"},
{"shoes", "Calzature"},
{"jewelry", "Gioielleria"},
{"chemist", "Erboristeria"},
{"pharmacy", "Farmacia"},
{"clinic", "Clinica"},
{"doctors", "Ambulatorio medico"},
{"dentist", "Dentista"},
{"hospital", "Ospedale"},
{"veterinary", "Veterinario"},
{"bank", "Banca"},
{"atm", "Bancomat"},
{"post_office", "Ufficio postale"},
{"police", "Polizia"},
{"fire_station", "Vigili del fuoco"},
{"townhall", "Municipio"},
{"courthouse", "Tribunale"},
{"embassy", "Ambasciata"},
{"school", "Scuola"},
{"prep_school", "Scuola preparatoria"},
{"flight_school", "Scuola di volo"},
{"sailing_school", "Scuola di vela"},
{"research_institute", "Istituto di ricerca"},
{"university", "Università"},
{"college", "Istituto superiore"},
{"kindergarten", "Asilo"},
{"library", "Biblioteca"},
{"tool_library", "Attrezzoteca"},
{"parking", "Parcheggio"},
{"bicycle_parking", "Parcheggio bici"},
{"covered", "Coperto"},
{"fuel", "Stazione di servizio"},
{"charging_station", "Ricarica auto elettriche"},
{"hotel", "Hotel"},
{"hostel", "Ostello"},
{"guest_house", "Affittacamere"},
{"camp_site", "Campeggio"},
{"caravan_site", "Area camper"},
{"viewpoint", "Punto panoramico"},
{"artwork", "Opera d'arte"},
{"monument", "Monumento"},
{"memorial", "Monumento commemorativo"},
{"castle", "Castello"},
{"ruins", "Rovine"},
{"archaeological_site", "Sito archeologico"},
{"lighthouse", "Faro"},
{"windmill", "Mulino a vento"},
{"watermill", "Mulino ad acqua"},
{"fountain", "Fontana"},
{"bench", "Panchina"},
{"toilets", "Bagni pubblici"},
{"drinking_water", "Acqua potabile"},
{"shelter", "Rifugio / Riparo"},
{"picnic_site", "Area picnic"},
{"bbq", "Area barbecue"},
{"hunting_stand", "Altana di caccia"},
{"beach_resort", "Stabilimento balneare"},
{"marina", "Porto turistico"},
{"slipway", "Scivolo per barche"},
{"fishing", "Pesca"},
{"horse_riding", "Equitazione"},
{"golf", "Golf"},
{"tennis", "Tennis"},
{"soccer", "Calcio"},
{"basketball", "Basket"},
{"volleyball", "Pallavolo"},
{"climbing", "Arrampicata"},
{"skate_park", "Skatepark"},
{"ice_rink", "Pista di pattinaggio"},
{"sauna", "Sauna"},
{"spa", "Centro benessere"},
{"massage", "Massaggi"},
{"hairdresser", "Parrucchiere"},
{"beauty", "Centro estetico"},
{"tattoo", "Studio tatuaggi"},
{"optician", "Ottico"},
{"hearing_aids", "Apparecchi acustici"},
{"travel_agency", "Agenzia di viaggi"},
{"estate_agent", "Agenzia immobiliare"},
{"lawyer", "Studio legale"},
{"accountant", "Commercialista"},
{"insurance", "Assicurazioni"},
{"it", "Informatica"},
{"telecommunication", "Telecomunicazioni"},
{"ngo", "ONG"},
{"association", "Associazione"},
{"company", "Azienda"},
{"government", "Ufficio pubblico"},
{"diplomatic", "Sede diplomatica"},
{"coworking", "Coworking"},
{"painter", "Imbianchino"},
{"carpenter", "Falegname"},
{"plumber", "Idraulico"},
{"electrician", "Elettricista"},
{"locksmith", "Fabbro"},
{"shoemaker", "Calzolaio"},
{"tailor", "Sarto"},
{"potter", "Ceramista"},
{"watchmaker", "Orologiaio"},
{"photographers", "Fotografo"},
{"beekeeper", "Apicoltore"},
{"blacksmith", "Fabbro ferraio"},
{"cave", "Grotta"},
{"peak", "Vetta"},
{"spring", "Sorgente"},
{"waterfall", "Cascata"},
{"beach", "Spiaggia"},
{"cliff", "Scogliera"},
{"bay", "Baia"},
{"cape", "Promontorio"},
{"island", "Isola"},
{"glacier", "Ghiacciaio"},
{"volcano", "Vulcano"},
{"wetland", "Zona umida"},
{"wood", "Bosco"},
{"forest", "Foresta"},
{"grassland", "Prateria"},
{"heath", "Brughiera"},
{"scrub", "Macchia"},
{"orchard", "Frutteto"},
{"vineyard", "Vigneto"},
{"animal_boarding", "Pensione per animali"},
{"animal_shelter", "Rifugio per animali"},
{"boat_rental", "Noleggio barche"},
{"community_centre", "Centro civico"},
{"youth_centre", "Centro giovani"},
{"give_box", "Scambio oggetti / Give box"},
{"lounger", "Lettino prendisole"},
{"mobile_money_agent", "Servizio pagamenti mobili"},
{"payment_centre", "Centro pagamenti"},
{"stage", "Palco"},
{"studio", "Studio"},
{"vending_machine", "Distributore automatico"},
{"excrement_bags", "Sacchetti per cani"},
{"food_bank", "Banco alimentare"},
{"soup_kitchen", "Mensa solidale"},
{"cairn", "Ometto di pietra"},
{"crane", "Gru"},
{"mast", "Palo / Antenna"},
{"communication", "Comunicazioni"},
{"prison", "Prigione"},
{"day_spa", "Day spa"},
{"nails", "Ricostruzione unghie / Nail salon"},
{"money_lender", "Prestiti / Finanziaria"},
{"dog_park", "Area cani"},
{"firepit", "Braciere / Area fuoco"},
{"hackerspace", "Hackerspace"},
{"indoor_play", "Area giochi al coperto"},
{"yoga", "Yoga"},
{"picnic_table", "Tavolo da picnic"},
{"sample_collection", "Centro prelievi"},
{"information", "Informazioni"},
{"guidepost", "Segnavia / Palina informativa"},
{"sculpture", "Scultura"},
{"statue", "Statua"},
{"power", "Energia"},
{"generator", "Generatore"},
{"wind", "Eolico"},
{"escape_game", "Escape room"}
};

auto it = kTokens.find(tok);
if (it != kTokens.end())
return it->second;

std::string out = tok;
std::replace(out.begin(), out.end(), '_', ' ');
return CapitalizeFirstUtf8(out);
}

std::string FallbackTranslateRawName(std::string const & raw)
{
static std::unordered_map<std::string, std::string> const kExactOverrides = {
{"man_made-cairn", "Segnavia artigianale"},
{"leisure-escape_game", "Escape room"},
{"leisure-dog_park", "Area cani"},
{"leisure-firepit", "Braciere / Area fuoco"},
{"leisure-hackerspace", "Hackerspace"},
{"leisure-indoor_play", "Area giochi al coperto"},
{"leisure-picnic_table", "Tavolo da picnic"},
{"building-guardhouse", "Corpo di guardia / Guardiola"}
};

auto oit = kExactOverrides.find(raw);
if (oit != kExactOverrides.end())
return CapitalizeFirstUtf8(oit->second);

std::vector<std::string> parts;
std::stringstream ss(raw);
std::string item;
while (std::getline(ss, item, '-'))
{
if (item.empty())
  continue;
std::string trPart = TranslateToken(item);
if (!parts.empty() && trPart == "Sport" && parts.back().find("sportivo") != std::string::npos)
  continue;
if (parts.empty() || parts.back() != trPart)
  parts.push_back(std::move(trPart));
}
if (parts.empty())
return CapitalizeFirstUtf8(raw);

std::string joined;
for (size_t i = 0; i < parts.size(); ++i)
{
if (i > 0)
  joined += " - ";
joined += parts[i];
}
return CapitalizeFirstUtf8(joined);
}

std::string FindItalianCategoryName(uint32_t type, std::string const & fallback)
{
std::string itName;
if (type != 0)
{
auto const & holder = GetDefaultCategories();
holder.ForEachNameByType(type, [&](CategoriesHolder::Category::Name const & name) {
  if (!itName.empty())
    return;
  std::string locale(CategoriesHolder::MapIntegerToLocale(name.m_locale));
  if (locale == "it" || locale.rfind("it-", 0) == 0 || locale.rfind("it_", 0) == 0)
    itName = name.m_name;
});
}

if (!itName.empty())
return CapitalizeFirstUtf8(itName);

return FallbackTranslateRawName(fallback);
}
}  // namespace

CreateFeatureDialog::CreateFeatureDialog(QWidget * parent, osm::NewFeatureCategories & cats) : QDialog(parent)
{
cats.AddLanguage("en");
cats.AddLanguage(languages::GetCurrentNorm());

QListWidget * allSortedList = new QListWidget();

struct Entry
{
std::string label;
uint32_t type;
};
std::vector<Entry> entries;
std::set<std::string> seenLabels;

auto const & c = classif();
for (auto const & name : cats.GetAllCreatableTypeNames())
{
uint32_t const type = c.GetTypeByReadableObjectName(name);
std::string const label = FindItalianCategoryName(type, name);
if (seenLabels.insert(label).second)
  entries.push_back(Entry{label, type});
}

std::sort(entries.begin(), entries.end(), [](Entry const & a, Entry const & b) {
return a.label < b.label;
});

for (auto const & e : entries)
{
auto * item = new QListWidgetItem(QString::fromStdString(e.label), allSortedList);
item->setData(Qt::UserRole, QVariant::fromValue<qulonglong>(e.type));
}

connect(allSortedList, &QAbstractItemView::clicked, this, &CreateFeatureDialog::OnListItemSelected);

QDialogButtonBox * dbb = new QDialogButtonBox();
QPushButton * closeBtn = dbb->addButton(QDialogButtonBox::Close);
if (closeBtn) closeBtn->setText(tr("Chiudi"));
connect(dbb, &QDialogButtonBox::clicked, this, &QDialog::reject);

QVBoxLayout * vBox = new QVBoxLayout();
vBox->addWidget(allSortedList);
vBox->addWidget(dbb);
setLayout(vBox);

setWindowTitle("Editor OSM");
}

void CreateFeatureDialog::OnListItemSelected(QModelIndex const & i)
{
bool ok = false;
qulonglong const storedType = i.data(Qt::UserRole).toULongLong(&ok);
if (ok && storedType != 0)
{
m_selectedType = static_cast<uint32_t>(storedType);
}
else
{
auto const clType = i.data(Qt::DisplayRole).toString().toStdString();
m_selectedType = classif().GetTypeByReadableObjectName(clType);
}
ASSERT(m_selectedType != ftype::GetEmptyValue(), ());

accept();
}
