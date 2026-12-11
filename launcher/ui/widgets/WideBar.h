#pragma once

#include <QAction>
#include <QMap>
#include <QMenu>
#include <QToolBar>

/// Vertically, the actions are laid out as rows grouped into cards. Each section between separators or spacers gets its
/// own card. Actions with the dynamic property "primary" are drawn as an accent button, and "destructive" ones get a red
/// icon.
class WideBar : public QToolBar {
    Q_OBJECT
    // Why: so we can enable / disable alt shortcuts in toolbuttons
    // with toolbuttons using setDefaultAction, theres no alt shortcuts
    Q_PROPERTY(bool useDefaultAction MEMBER m_use_default_action)

   public:
    explicit WideBar(const QString& title, QWidget* parent = nullptr);
    explicit WideBar(QWidget* parent = nullptr);
    ~WideBar() override = default;

    void addAction(QAction* action);
    void addSeparator();

    void insertSpacer(QAction* action);
    QAction* insertSeparator(QAction* before);
    void insertActionBefore(QAction* before, QAction* action);
    void insertActionAfter(QAction* after, QAction* action);
    QAction* insertWidgetBefore(QAction* before, QWidget* widget);

    QMenu* createContextMenu(QWidget* parent = nullptr, const QString& title = QString());

    void removeAction(QAction* action);

    bool reservesIconColumn() const;
    QMargins inspectorGap() const;

   protected:
    void paintEvent(QPaintEvent* event) override;
    void changeEvent(QEvent* event) override;

   private:
    friend class ActionButton;
    void updateInspectorLayout();
    /// Call when rows are added, removed, shown or hidden.
    void updateSections();

    struct BarEntry {
        enum class Type { None, Action, Separator, Spacer } type = Type::None;
        QAction* bar_action = nullptr;
        QAction* menu_action = nullptr;
    };

    auto getMatching(QAction* act) -> QList<BarEntry>::iterator;

   private:
    QList<BarEntry> m_entries;

    bool m_use_default_action = false;
};
