#include "LibraryPanel.h"
#include "Colours.h"
#include <map>

using namespace ShooterColours;

namespace
{
    // Importierter Wurzelordner = erstes Segment des relativen Pfads
    juce::String rootOf (const juce::String& folder)
    {
        return folder.upToFirstOccurrenceOf ("/", false, false);
    }

    void drawFolderIcon (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c)
    {
        juce::Path p;
        const float x = r.getX(), y = r.getY(), w = r.getWidth(), h = r.getHeight();
        p.startNewSubPath (x, y + h * 0.2f);
        p.lineTo (x + w * 0.38f, y + h * 0.2f);
        p.lineTo (x + w * 0.5f, y + h * 0.36f);
        p.lineTo (x + w, y + h * 0.36f);
        p.lineTo (x + w, y + h);
        p.lineTo (x, y + h);
        p.closeSubPath();
        g.setColour (c);
        g.fillPath (p);
    }
}

LibraryPanel::LibraryPanel (OneShooterProcessor& p) : processor (p)
{
    search.setTextToShowWhenEmpty ("Search all (e.g. kick 909)", textDim);
    search.setFont (juce::FontOptions (13.0f));
    search.setColour (juce::TextEditor::backgroundColourId, inset);
    search.setColour (juce::TextEditor::outlineColourId, cardBorder);
    search.setColour (juce::TextEditor::focusedOutlineColourId, accent);
    search.setColour (juce::TextEditor::textColourId, text);
    search.setIndents (8, 6);
    search.onTextChange = [this] { rebuild(); };
    addAndMakeVisible (search);

    list.setRowHeight (38);
    list.setColour (juce::ListBox::backgroundColourId, juce::Colours::transparentBlack);
    list.setColour (juce::ListBox::outlineColourId, juce::Colours::transparentBlack);
    list.getViewport()->setScrollBarThickness (6);
    list.setWantsKeyboardFocus (true);
    addAndMakeVisible (list);

    upButton.onClick = [this] { goUp(); };
    upButton.setTooltip ("Up one folder");
    addAndMakeVisible (upButton);

    addButton.onClick = [this] { chooseFolder(); };
    clearButton.onClick = [this] { processor.getLibrary().clear(); };
    rescanButton.onClick = [this] { processor.getLibrary().rescanAll(); refreshStatus(); };
    addButton.setTooltip ("Add a folder: all one-shots inside are indexed and analysed (root note, category)");
    rescanButton.setTooltip ("Rescan all added folders: new samples are added, missing ones removed, everything analysed again");
    clearButton.setTooltip ("Remove all folders from the library (your files stay where they are)");
    addAndMakeVisible (addButton);
    addAndMakeVisible (rescanButton);
    addAndMakeVisible (clearButton);

    previewButton.getProperties().set ("label", "PREVIEW");
    previewButton.getProperties().set ("accent", accent.toString());
    previewButton.setTooltip ("Preview: play a sample when you click it. While your DAW is playing, a click only swaps the sample, "
                              "so your pattern plays it in time.");
    previewButton.setToggleState (processor.previewOnClick, juce::dontSendNotification);
    previewButton.onClick = [this] { processor.previewOnClick = previewButton.getToggleState(); };
    addAndMakeVisible (previewButton);

    // Kategorie-Filter
    juce::StringArray chipNames { "All" };
    chipNames.addArray (SampleAnalysis::categories());
    for (auto& n : chipNames)
    {
        auto* b = chips.add (new juce::TextButton (n));
        b->getProperties().set ("chip", true);
        b->setColour (juce::TextButton::textColourOffId, textDim);
        b->setColour (juce::TextButton::textColourOnId, bgBottom);
        b->setClickingTogglesState (true);
        b->setRadioGroupId (4711);
        b->setToggleState (n == "All", juce::dontSendNotification);
        b->onClick = [this, b, n]
        {
            if (! b->getToggleState()) return;
            activeCategory = n == "All" ? juce::String() : n;
            rebuild();
        };
        addAndMakeVisible (b);
    }

    status.setFont (juce::FontOptions (11.0f));
    status.setColour (juce::Label::textColourId, textDim);
    addAndMakeVisible (status);

    processor.getLibrary().addChangeListener (this);
    all = processor.getLibrary().getEntries();
    revealLoaded();
    rebuild();
}

LibraryPanel::~LibraryPanel()
{
    processor.getLibrary().removeChangeListener (this);
}

//==============================================================================
void LibraryPanel::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (card);
    g.fillRoundedRectangle (r, 10.0f);
    g.setColour (cardBorder);
    g.drawRoundedRectangle (r.reduced (0.5f), 10.0f, 1.0f);

    g.setColour (accent);
    g.fillEllipse (14.0f, 17.0f, 7.0f, 7.0f);
    g.setColour (text);
    g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
    g.drawText ("LIBRARY", 28, 12, 120, 18, juce::Justification::centredLeft);
    g.setColour (textDim);
    g.setFont (juce::FontOptions (11.0f));
    g.drawText (juce::String ((int) all.size()) + " one-shots", getWidth() - 130, 12, 116, 18,
                juce::Justification::centredRight);

    // Breadcrumb
    g.setColour (inset);
    g.fillRoundedRectangle (crumbArea.toFloat(), 6.0f);
    const bool searching = search.getText().isNotEmpty();
    const juce::String crumb = searching ? juce::String ("Search results")
                                         : (currentPath.isEmpty() ? juce::String ("All folders")
                                                                  : currentPath);
    g.setColour (searching || currentPath.isEmpty() ? textDim : text);
    g.setFont (juce::FontOptions (11.5f, juce::Font::bold));
    g.drawText (crumb, crumbArea.withTrimmedLeft (10).withTrimmedRight (6), juce::Justification::centredLeft, true);

    if (all.empty())
    {
        auto hint = getLocalBounds().reduced (24).withTrimmedTop (120).withTrimmedBottom (70);
        g.setColour (textDim);
        g.setFont (juce::FontOptions (13.0f));
        g.drawFittedText ("Drop a folder with samples here.\n\nAll one-shots inside it\n(including subfolders)\nare found and indexed.\nYour files stay where they are.",
                          hint, juce::Justification::centredTop, 8);
    }
}

void LibraryPanel::resized()
{
    auto r = getLocalBounds().reduced (10);
    r.removeFromTop (28);
    search.setBounds (r.removeFromTop (30));
    r.removeFromTop (8);

    chipArea = r.removeFromTop (50);
    {
        auto ca = chipArea;
        const int perRow = 5;
        for (int row = 0; row < 2; ++row)
        {
            auto line = ca.removeFromTop (22);
            const int w = line.getWidth() / perRow;
            for (int i = 0; i < perRow; ++i)
            {
                const int idx = row * perRow + i;
                if (idx < chips.size())
                    chips[idx]->setBounds (line.removeFromLeft (w).reduced (2, 0));
            }
            ca.removeFromTop (6);
        }
    }
    r.removeFromTop (6);

    auto crumb = r.removeFromTop (28);
    upButton.setBounds (crumb.removeFromLeft (28));
    crumb.removeFromLeft (6);
    crumbArea = crumb;
    r.removeFromTop (6);

    auto bottom = r.removeFromBottom (58);
    auto statusRow = bottom.removeFromBottom (24);
    previewButton.setBounds (statusRow.removeFromRight (96).reduced (0, 1));
    status.setBounds (statusRow);
    bottom.removeFromBottom (6);
    const int bw = (bottom.getWidth() - 12) / 3;
    addButton.setBounds (bottom.removeFromLeft (bw));
    bottom.removeFromLeft (6);
    rescanButton.setBounds (bottom.removeFromLeft (bw));
    bottom.removeFromLeft (6);
    clearButton.setBounds (bottom);

    r.removeFromBottom (6);
    list.setBounds (r);
}

void LibraryPanel::paintListBoxItem (int row, juce::Graphics& g, int w, int h, bool selected)
{
    if (row < 0 || row >= (int) items.size())
        return;
    const auto& it = items[(size_t) row];

    auto r = juce::Rectangle<float> (0.0f, 1.0f, (float) w - 2.0f, (float) h - 2.0f);
    if (selected)
    {
        g.setColour (accent.withAlpha (0.16f));
        g.fillRoundedRectangle (r, 6.0f);
    }
    else if (row % 2 == 0)
    {
        g.setColour (juce::Colours::white.withAlpha (0.02f));
        g.fillRoundedRectangle (r, 6.0f);
    }

    if (it.type != Item::sample)
    {
        drawFolderIcon (g, { 12.0f, (float) h * 0.5f - 7.0f, 18.0f, 14.0f },
                        it.type == Item::up ? textDim : accent2.withAlpha (0.85f));
        g.setColour (it.type == Item::up ? textDim : text);
        g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
        g.drawText (it.label, 40, 0, w - 100, h, juce::Justification::centredLeft, true);
        if (it.type == Item::folder)
        {
            g.setColour (textDim);
            g.setFont (juce::FontOptions (11.0f));
            g.drawText (juce::String (it.count), w - 60, 0, 40, h, juce::Justification::centredRight);
            g.drawText (">", w - 18, 0, 12, h, juce::Justification::centred);
        }
        return;
    }

    const auto& e = it.entry;
    const bool loaded = e.file == processor.getLoadedFile();
    if (loaded)
    {
        g.setColour (accent);
        g.fillRoundedRectangle (2.0f, 8.0f, 3.0f, (float) h - 16.0f, 1.5f);
    }

    g.setColour (selected || loaded ? text : text.withAlpha (0.85f));
    g.setFont (juce::FontOptions (13.0f, loaded ? juce::Font::bold : juce::Font::plain));
    if (search.getText().isNotEmpty())
    {
        g.drawText (e.name, 12, 4, w - 140, h / 2 - 2, juce::Justification::bottomLeft, true);
        g.setColour (textDim);
        g.setFont (juce::FontOptions (10.5f));
        g.drawText (e.folder, 12, h / 2 + 3, w - 140, h / 2 - 5, juce::Justification::topLeft, true);
    }
    else
    {
        g.drawText (e.name, 12, 0, w - 140, h, juce::Justification::centredLeft, true);
    }

    // rechts: Grundton, Kategorie, Laenge
    auto right = juce::Rectangle<int> (w - 128, 0, 120, h);
    g.setFont (juce::FontOptions (10.5f));
    g.setColour (textDim);
    g.drawText (juce::String (juce::roundToInt (e.seconds * 1000.0)) + " ms", right.removeFromRight (46), juce::Justification::centredRight);
    right.removeFromRight (6);
    if (e.hasRoot())
    {
        g.setColour (accent2);
        g.setFont (juce::FontOptions (11.5f, juce::Font::bold));
        g.drawText (SampleAnalysis::pitchClassName (e.root), right.removeFromRight (24), juce::Justification::centred);
    }
    else
        right.removeFromRight (24);
    right.removeFromRight (4);
    if (e.category.isNotEmpty())
    {
        auto tag = right.removeFromRight (40).withSizeKeepingCentre (40, 16).toFloat();
        g.setColour (juce::Colours::white.withAlpha (0.06f));
        g.fillRoundedRectangle (tag, 4.0f);
        g.setColour (textDim);
        g.setFont (juce::FontOptions (9.5f, juce::Font::bold));
        g.drawText (e.category.toUpperCase(), tag, juce::Justification::centred);
    }
}

//==============================================================================
void LibraryPanel::rebuild()
{
    items.clear();
    const auto query = search.getText().toLowerCase();

    if (query.isNotEmpty())
    {
        const auto terms = juce::StringArray::fromTokens (query, " ", "");
        for (auto& e : all)
        {
            const auto hay = (e.name + " " + e.folder).toLowerCase();
            bool ok = true;
            for (auto& t : terms)
                if (t.isNotEmpty() && ! hay.contains (t)) { ok = false; break; }
            if (ok && matchesCategory (e))
                items.push_back ({ Item::sample, e.name, e.folder, 0, e });
        }
    }
    else
    {
        if (currentPath.isEmpty())
        {
            // Oberste Ebene: nur die importierten Ordner
            std::map<juce::String, int> roots;
            for (auto& e : all)
                if (matchesCategory (e))
                    roots[rootOf (e.folder)]++;
            std::vector<std::pair<juce::String, int>> folders (roots.begin(), roots.end());
            std::sort (folders.begin(), folders.end(), [] (const auto& x, const auto& y) { return x.first.compareNatural (y.first) < 0; });
            for (auto& f : folders)
                items.push_back ({ Item::folder, f.first, f.first, f.second, {} });
        }
        else
        {
            // Im Ordner: alle Samples flach, Unterordner aufgeloest
            items.push_back ({ Item::up, "..", {}, 0, {} });
            for (auto& e : siblingsOf (currentPath))
                if (matchesCategory (e))
                    items.push_back ({ Item::sample, e.name, e.folder, 0, e });
        }
    }

    lastAuditioned = -1;
    suppressAudition = true;
    list.updateContent();
    list.deselectAllRows();

    const auto loaded = processor.getLoadedFile();
    for (int i = 0; i < (int) items.size(); ++i)
        if (items[(size_t) i].type == Item::sample && items[(size_t) i].entry.file == loaded)
        {
            list.selectRow (i);
            lastAuditioned = i;
            break;
        }
    suppressAudition = false;

    upButton.setEnabled (currentPath.isNotEmpty() && search.getText().isEmpty());
    repaint();
}

void LibraryPanel::openFolder (const juce::String& path)
{
    currentPath = path;
    rebuild();
    list.scrollToEnsureRowIsOnscreen (0);
}

void LibraryPanel::goUp()
{
    if (search.getText().isNotEmpty() || currentPath.isEmpty())
        return;
    const auto from = currentPath;
    openFolder ({});
    for (int i = 0; i < (int) items.size(); ++i)
        if (items[(size_t) i].type == Item::folder && items[(size_t) i].path == from)
        {
            suppressAudition = true;
            list.selectRow (i);
            suppressAudition = false;
            break;
        }
}

void LibraryPanel::selectedRowsChanged (int lastRowSelected)
{
    if (suppressAudition || lastRowSelected < 0 || lastRowSelected >= (int) items.size())
        return;
    if (items[(size_t) lastRowSelected].type == Item::sample)
        audition (lastRowSelected);
}

void LibraryPanel::listBoxItemClicked (int row, const juce::MouseEvent& e)
{
    if (row < 0 || row >= (int) items.size())
        return;
    const auto type = items[(size_t) row].type;
    const auto path = items[(size_t) row].path;
    if (e.mods.isPopupMenu())
    {
        if (type == Item::folder) showFolderMenu (path);
        return;
    }
    if (type == Item::up)            goUp();
    else if (type == Item::folder)   openFolder (path);
    else if (row == lastAuditioned)  audition (row);   // nochmal abspielen
}

void LibraryPanel::returnKeyPressed (int row)
{
    if (row < 0 || row >= (int) items.size())
        return;
    const auto type = items[(size_t) row].type;
    if (type == Item::up)            goUp();
    else if (type == Item::folder)   openFolder (items[(size_t) row].path);
    else                             audition (row);
}

bool LibraryPanel::loadAndPlay (const juce::File& file)
{
    if (file != processor.getLoadedFile())
    {
        if (! file.existsAsFile() || ! processor.loadSample (file))
        {
            status.setText ("File not found: " + file.getFileName(), juce::dontSendNotification);
            return false;
        }
    }
    // Vorspielen nur wenn gewuenscht und die DAW steht. Laeuft eine Sequenz, spielt sie das neue Sample im Takt.
    if (processor.previewOnClick && ! processor.isHostPlaying())
        processor.triggerPreview();
    return true;
}

void LibraryPanel::audition (int row)
{
    if (row < 0 || row >= (int) items.size() || items[(size_t) row].type != Item::sample)
        return;
    if (loadAndPlay (items[(size_t) row].entry.file))
    {
        lastAuditioned = row;
        list.repaint();
    }
}

std::vector<SampleLibrary::Entry> LibraryPanel::siblingsOf (const juce::String& root) const
{
    std::vector<SampleLibrary::Entry> result;
    for (auto& e : all)
        if (rootOf (e.folder) == root)
            result.push_back (e);
    std::sort (result.begin(), result.end(), [] (const auto& a, const auto& b)
    {
        const int c = a.name.compareNatural (b.name);
        return c != 0 ? c < 0 : a.folder.compareNatural (b.folder) < 0;
    });
    return result;
}

juce::String LibraryPanel::folderOfLoaded() const
{
    const auto loaded = processor.getLoadedFile();
    for (auto& e : all)
        if (e.file == loaded)
            return e.folder;
    return {};
}

void LibraryPanel::revealLoaded()
{
    const auto loaded = processor.getLoadedFile();
    for (auto& e : all)
        if (e.file == loaded)
        {
            if (search.getText().isEmpty())
                currentPath = rootOf (e.folder);
            return;
        }
}

void LibraryPanel::step (int delta)
{
    const auto loaded = processor.getLoadedFile();
    if (loaded == juce::File())
        return;

    std::vector<juce::File> siblings;
    const bool inIndex = std::any_of (all.begin(), all.end(), [&] (const auto& e) { return e.file == loaded; });
    const auto folder = folderOfLoaded();

    if (inIndex)
    {
        // Alle One-Shots im selben importierten Ordner (flach)
        for (auto& e : siblingsOf (rootOf (folder)))
            siblings.push_back (e.file);
    }
    else
    {
        // Nicht im Index: Audiodateien im selben Ordner auf der Platte
        for (auto& f : loaded.getParentDirectory().findChildFiles (juce::File::findFiles, false,
                                                                  "*.wav;*.aif;*.aiff;*.flac;*.mp3;*.ogg;*.m4a;*.caf"))
            if (! f.getFileName().startsWithChar ('.'))
                siblings.push_back (f);
        std::sort (siblings.begin(), siblings.end(), [] (const auto& a, const auto& b)
                   { return a.getFileName().compareNatural (b.getFileName()) < 0; });
    }

    if (siblings.size() < 2)
        return;

    int idx = 0;
    for (int i = 0; i < (int) siblings.size(); ++i)
        if (siblings[(size_t) i] == loaded) { idx = i; break; }
    idx = (idx + delta + (int) siblings.size()) % (int) siblings.size();

    if (loadAndPlay (siblings[(size_t) idx]))
    {
        if (inIndex && search.getText().isEmpty())
            currentPath = rootOf (folder);
        rebuild();
        if (lastAuditioned >= 0)
            list.scrollToEnsureRowIsOnscreen (lastAuditioned);
    }
}

void LibraryPanel::chooseFolder()
{
    chooser = std::make_unique<juce::FileChooser> ("Add sample folder");
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
                          [this] (const juce::FileChooser& fc)
                          {
                              auto dir = fc.getResult();
                              if (dir.isDirectory())
                                  processor.getLibrary().addFolder (dir);
                          });
}

void LibraryPanel::changeListenerCallback (juce::ChangeBroadcaster*)
{
    auto entries = processor.getLibrary().getEntries();
    if (entries.size() != all.size() || activeCategory.isNotEmpty())
    {
        all = std::move (entries);
        rebuild();
    }
    else
    {
        // Gleiche Anzahl (z. B. Analyse fertig): Daten aktualisieren, Auswahl behalten
        all = std::move (entries);
        for (auto& it : items)
            if (it.type == Item::sample)
                for (auto& e : all)
                    if (e.file == it.entry.file) { it.entry = e; break; }
        list.repaint();
    }
    refreshStatus();
}

void LibraryPanel::refreshStatus()
{
    auto& lib = processor.getLibrary();
    if (lib.isScanning() && lib.getCurrentFolderName().isNotEmpty())
        status.setText ("Scanning " + lib.getCurrentFolderName() + " ... " + juce::String (lib.getFilesChecked())
                            + " files, " + juce::String (lib.getOneShotsFound()) + " one-shots",
                        juce::dontSendNotification);
    else if (lib.isScanning() || lib.getAnalysePending() > 0)
        status.setText ("Analysing ... " + juce::String (lib.getAnalysePending()) + " left", juce::dontSendNotification);
    else
        status.setText (all.empty() ? juce::String ("No index yet") : juce::String ((int) all.size()) + " one-shots indexed",
                        juce::dontSendNotification);
}

bool LibraryPanel::matchesCategory (const SampleLibrary::Entry& e) const
{
    return activeCategory.isEmpty() || e.category == activeCategory;
}

void LibraryPanel::showFolderMenu (const juce::String& rootName)
{
    juce::PopupMenu m;
    m.addSectionHeader (rootName);
    m.addItem (1, "Rescan folder");
    m.addItem (2, "Remove from library");
    m.showMenuAsync (juce::PopupMenu::Options(),
                     [safe = juce::Component::SafePointer<LibraryPanel> (this), rootName] (int res)
                     {
                         if (safe == nullptr) return;
                         if (res == 1) safe->processor.getLibrary().rescanFolder (rootName);
                         if (res == 2) safe->processor.getLibrary().removeFolder (rootName);
                         safe->refreshStatus();
                     });
}
