#include "qt/bookmark_dialog.hpp"

#include "map/bookmark_manager.hpp"
#include "map/framework.hpp"

#include "platform/measurement_utils.hpp"

#include <QtCore/QFile>

#include <QtWidgets/QFileDialog>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QHeaderView>
#include <QtWidgets/QLabel>
#include <QtWidgets/QMessageBox>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QTreeWidget>
#include <QtWidgets/QVBoxLayout>

namespace qt
{
using namespace std::placeholders;

BookmarkDialog::BookmarkDialog(QWidget * parent, Framework & framework)
  : QDialog(parent, Qt::WindowTitleHint | Qt::WindowSystemMenuHint)
  , m_framework(framework)
{
  setWindowModality(Qt::WindowModal);

  QPushButton * closeButton = new QPushButton(tr("Chiudi"), this);
  closeButton->setDefault(true);
  connect(closeButton, &QAbstractButton::clicked, this, &BookmarkDialog::OnCloseClick);

  QPushButton * deleteButton = new QPushButton(tr("Elimina"), this);
  connect(deleteButton, &QAbstractButton::clicked, this, &BookmarkDialog::OnDeleteClick);

  QPushButton * importButton = new QPushButton(tr("Importa KML, KMZ, GPX"), this);
  connect(importButton, &QAbstractButton::clicked, this, &BookmarkDialog::OnImportClick);

  QPushButton * exportButton = new QPushButton(tr("Esporta KMZ"), this);
  connect(exportButton, &QAbstractButton::clicked, this, &BookmarkDialog::OnExportClick);

  m_tree = new QTreeWidget(this);
  m_tree->setColumnCount(2);
  QStringList columnLabels;
  columnLabels << tr("Segnalibri e tracce") << "";
  m_tree->setHeaderLabels(columnLabels);
  m_tree->setSelectionBehavior(QAbstractItemView::SelectionBehavior::SelectItems);
  connect(m_tree, &QTreeWidget::itemClicked, this, &BookmarkDialog::OnItemClick);

  QHBoxLayout * horizontalLayout = new QHBoxLayout();
  horizontalLayout->addStretch();
  horizontalLayout->addWidget(importButton);
  horizontalLayout->addWidget(exportButton);
  horizontalLayout->addWidget(deleteButton);
  horizontalLayout->addWidget(closeButton);

  QVBoxLayout * verticalLayout = new QVBoxLayout();
  verticalLayout->addWidget(m_tree);
  verticalLayout->addLayout(horizontalLayout);
  setLayout(verticalLayout);

  setWindowTitle(tr("Segnalibri e tracce"));
  resize(700, 600);

  BookmarkManager::AsyncLoadingCallbacks callbacks;
  callbacks.m_onStarted = std::bind(&BookmarkDialog::OnAsyncLoadingStarted, this);
  callbacks.m_onFinished = std::bind(&BookmarkDialog::OnAsyncLoadingFinished, this);
  callbacks.m_onFileSuccess = std::bind(&BookmarkDialog::OnAsyncLoadingFileSuccess, this, _1, _2);
  callbacks.m_onFileError = std::bind(&BookmarkDialog::OnAsyncLoadingFileError, this, _1, _2);
  m_framework.GetBookmarkManager().SetAsyncLoadingCallbacks(std::move(callbacks));
}

void BookmarkDialog::OnAsyncLoadingStarted()
{
  FillTree();
}

void BookmarkDialog::OnAsyncLoadingFinished()
{
  FillTree();
}

void BookmarkDialog::OnAsyncLoadingFileSuccess(std::string const & fileName, bool isTemporaryFile)
{
  LOG(LINFO, ("OnAsyncLoadingFileSuccess", fileName, isTemporaryFile));
}

void BookmarkDialog::OnAsyncLoadingFileError(std::string const & fileName, bool isTemporaryFile)
{
  LOG(LERROR, ("OnAsyncLoadingFileError", fileName, isTemporaryFile));
}

void BookmarkDialog::OnItemClick(QTreeWidgetItem * item, int column)
{
  if (column != 1)
    return;

  auto const categoryIt = m_categories.find(item);
  if (categoryIt != m_categories.cend())
  {
    done(0);
    m_framework.ShowBookmarkCategory(categoryIt->second);
    return;
  }

  auto const bookmarkIt = m_bookmarks.find(item);
  if (bookmarkIt != m_bookmarks.cend())
  {
    done(0);
    m_framework.ShowBookmark(bookmarkIt->second);
    return;
  }

  auto const trackIt = m_tracks.find(item);
  if (trackIt != m_tracks.cend())
  {
    done(0);
    m_framework.ShowTrack(trackIt->second);
    return;
  }
}

void BookmarkDialog::OnCloseClick()
{
  done(0);
}

void BookmarkDialog::OnImportClick()
{
  auto const files = QFileDialog::getOpenFileNames(this /* parent */, tr("Apri KML, KMZ, GPX..."), QString() /* dir */,
                                                   "KML, KMZ, GPX files (*.kml *.KML *.kmz *.KMZ, *.gpx *.GPX)");

  for (auto const & name : files)
  {
    auto const file = name.toStdString();
    if (file.empty())
      continue;

    m_framework.GetBookmarkManager().LoadBookmark(file, false /* isTemporaryFile */);
  }
}

void BookmarkDialog::OnExportClick()
{
  auto const selected = m_tree->selectedItems();
  if (selected.empty())
  {
    QMessageBox ask(this);
    ask.setIcon(QMessageBox::Information);
    ask.setText(tr("Seleziona una categoria di segnalibri da esportare."));
    ask.addButton(tr("OK"), QMessageBox::NoRole);
    ask.exec();
    return;
  }

  auto const categoryIt = m_categories.find(selected.front());
  if (categoryIt == m_categories.cend())
  {
    QMessageBox ask(this);
    ask.setIcon(QMessageBox::Warning);
    ask.setText(tr("L'elemento selezionato non è una categoria di segnalibri."));
    ask.addButton(tr("OK"), QMessageBox::NoRole);
    ask.exec();
    return;
  }

  auto const name =
      QFileDialog::getSaveFileName(this /* parent */, tr("Esporta KMZ..."), QString() /* dir */, "KMZ files (*.kmz)");
  if (name.isEmpty())
    return;

  m_framework.GetBookmarkManager().PrepareFileForSharing({categoryIt->second},
                                                         [this, name](BookmarkManager::SharingResult const & result)
  {
    if (result.m_code == BookmarkManager::SharingResult::Code::Success)
    {
      QFile::rename(QString(result.m_sharingPath.c_str()), name);

      QMessageBox ask(this);
      ask.setIcon(QMessageBox::Information);
      ask.setText(tr("Segnalibri esportati correttamente."));
      ask.addButton(tr("OK"), QMessageBox::NoRole);
      ask.exec();
    }
    else
    {
      QMessageBox ask(this);
      ask.setIcon(QMessageBox::Critical);
      ask.setText(tr("Impossibile esportare i segnalibri: ") + result.m_errorString.c_str());
      ask.addButton(tr("OK"), QMessageBox::NoRole);
      ask.exec();
    }
  }, KmlFileType::Text);
}

void BookmarkDialog::OnDeleteClick()
{
  auto & bm = m_framework.GetBookmarkManager();
  for (auto const item : m_tree->selectedItems())
  {
    auto const categoryIt = m_categories.find(item);
    if (categoryIt != m_categories.cend())
    {
      if (m_categories.size() == 1)
      {
        QMessageBox ask(this);
        ask.setIcon(QMessageBox::Information);
        ask.setText(tr("Impossibile eliminare l'ultima categoria."));
        ask.addButton(tr("OK"), QMessageBox::NoRole);
        ask.exec();
      }
      else
      {
        bm.GetEditSession().DeleteBmCategory(categoryIt->second, true);
        FillTree();
      }
      return;
    }

    auto const bookmarkIt = m_bookmarks.find(item);
    if (bookmarkIt != m_bookmarks.cend())
    {
      bm.GetEditSession().DeleteBookmark(bookmarkIt->second);
      FillTree();
      return;
    }

    auto const trackIt = m_tracks.find(item);
    if (trackIt != m_tracks.cend())
    {
      bm.GetEditSession().DeleteTrack(trackIt->second);
      FillTree();
      return;
    }
  }

  QMessageBox ask(this);
  ask.setIcon(QMessageBox::Warning);
  ask.setText(tr("Seleziona una categoria, un segnalibro o una traccia da eliminare."));
  ask.addButton(tr("OK"), QMessageBox::NoRole);
  ask.exec();
}

QTreeWidgetItem * BookmarkDialog::CreateTreeItem(std::string const & title, QTreeWidgetItem * parent)
{
  QStringList labels;
  labels << QString::fromStdString(title) << tr(parent != nullptr ? "Mostra sulla mappa" : "");

  QTreeWidgetItem * item = new QTreeWidgetItem(labels);
  if (parent)
    parent->addChild(item);

  return item;
}

void BookmarkDialog::FillTree()
{
  m_tree->setSortingEnabled(false);
  m_tree->clear();
  m_categories.clear();
  m_bookmarks.clear();
  m_tracks.clear();

  auto categoriesItem = CreateTreeItem("Categorie", nullptr);

  auto const & bm = m_framework.GetBookmarkManager();

  if (!bm.IsAsyncLoadingInProgress())
  {
    for (auto catId : bm.GetUnsortedBmGroupsIdList())
    {
      auto categoryItem = CreateTreeItem(bm.GetCategoryName(catId), categoriesItem);
      m_categories[categoryItem] = catId;

      for (auto bookmarkId : bm.GetUserMarkIds(catId))
      {
        auto const bookmark = bm.GetBookmark(bookmarkId);
        auto name = GetPreferredBookmarkStr(bookmark->GetName());
        if (name.empty())
        {
          name = measurement_utils::FormatLatLon(mercator::YToLat(bookmark->GetPivot().y),
                                                 mercator::XToLon(bookmark->GetPivot().x), true /* withComma */);
        }
        auto bookmarkItem = CreateTreeItem(name + " (Bookmark)", categoryItem);
        m_bookmarks[bookmarkItem] = bookmarkId;
      }

      for (auto trackId : bm.GetTrackIds(catId))
      {
        auto const track = bm.GetTrack(trackId);
        auto name = track->GetName();
        if (name.empty())
          name = "Senza nome";
        auto trackItem = CreateTreeItem(name + " (Track)", categoryItem);
        trackItem->setForeground(0, Qt::darkGreen);
        m_tracks[trackItem] = trackId;
      }
    }
  }
  else
  {
    CreateTreeItem("Caricamento in corso...", categoriesItem);
  }

  m_tree->addTopLevelItem(categoriesItem);
  m_tree->expandAll();
  m_tree->setCurrentItem(categoriesItem);

  m_tree->header()->setSectionResizeMode(0, QHeaderView::Stretch);
  m_tree->header()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
}

void BookmarkDialog::ShowModal()
{
  FillTree();
  exec();
}
}  // namespace qt
