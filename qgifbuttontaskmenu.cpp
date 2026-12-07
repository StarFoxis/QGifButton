#include "qgifbuttontaskmenu.h"
#include "qgifbutton.h"

#include <QDesignerFormWindowInterface>
#include <QDesignerFormWindowCursorInterface>

#include <QAction>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QLabel>
#include <QListWidget>
#include <QMap>
#include <QPushButton>
#include <QStringList>
#include <QVBoxLayout>
#include <QXmlStreamReader>

namespace {

QMap<QString, QString> collectGifs(QDesignerFormWindowInterface *form)
{
    QMap<QString, QString> result;
    if (!form)
        return result;

    QStringList qrcFiles = form->resourceFiles();
    qrcFiles += form->activeResourceFilePaths();
    qrcFiles.removeDuplicates();

    form->activateResourceFilePaths(qrcFiles);

    for (const QString &qrcPath : qrcFiles) {
        QFile file(qrcPath);
        if (!file.open(QIODevice::ReadOnly))
            continue;

        const QDir dir = QFileInfo(qrcPath).absoluteDir();
        QXmlStreamReader xml(&file);
        QString prefix = QStringLiteral("/");

        while (!xml.atEnd()) {
            if (xml.readNext() != QXmlStreamReader::StartElement)
                continue;

            const QString name = xml.name().toString();
            if (name == QLatin1String("qresource")) {
                prefix = xml.attributes().value(QStringLiteral("prefix")).toString();
                if (prefix.isEmpty())
                    prefix = QStringLiteral("/");
            } else if (name == QLatin1String("file")) {
                const QString alias = xml.attributes().value(QStringLiteral("alias")).toString();
                const QString rel = xml.readElementText().trimmed();
                if (rel.isEmpty() || !rel.endsWith(QLatin1String(".gif"), Qt::CaseInsensitive))
                    continue;

                QString res = QLatin1Char(':') + prefix;
                if (!res.endsWith(QLatin1Char('/')))
                    res += QLatin1Char('/');
                res += alias.isEmpty() ? rel : alias;

                result.insert(res, dir.absoluteFilePath(rel));
            }
        }
    }
    return result;
}

bool pickGifPath(QWidget *parent, QDesignerFormWindowInterface *form,
                 const QString &current, QString *result)
{
    const QMap<QString, QString> gifs = collectGifs(form);

    QDialog dialog(parent);
    dialog.setWindowTitle(QObject::tr("Select GIF"));

    auto *layout = new QVBoxLayout(&dialog);
    layout->addWidget(new QLabel(QObject::tr("GIF images from the form resources:"), &dialog));

    auto *list = new QListWidget(&dialog);
    list->setViewMode(QListView::IconMode);
    list->setIconSize(QSize(64, 64));
    list->setResizeMode(QListView::Adjust);
    list->setMovement(QListView::Static);
    list->setSpacing(8);
    list->setMinimumSize(440, 280);

    for (auto it = gifs.cbegin(); it != gifs.cend(); ++it) {
        auto *item = new QListWidgetItem(QIcon(it.key()), QFileInfo(it.key()).fileName(), list);
        item->setData(Qt::UserRole, it.key());
        item->setToolTip(it.key());
        if (it.key() == current)
            list->setCurrentItem(item);
    }
    if (!list->currentItem() && list->count() > 0)
        list->setCurrentRow(0);
    layout->addWidget(list);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    auto *browse = buttons->addButton(QObject::tr("File..."), QDialogButtonBox::ActionRole);
    auto *clear  = buttons->addButton(QObject::tr("Clear"),   QDialogButtonBox::ResetRole);
    layout->addWidget(buttons);

    QString chosen;
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, [&] {
        if (list->currentItem())
            chosen = list->currentItem()->data(Qt::UserRole).toString();
        dialog.accept();
    });
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    QObject::connect(list, &QListWidget::itemDoubleClicked, &dialog, [&](QListWidgetItem *item) {
        chosen = item->data(Qt::UserRole).toString();
        dialog.accept();
    });
    QObject::connect(clear, &QPushButton::clicked, &dialog, [&] {
        chosen.clear();
        dialog.accept();
    });
    QObject::connect(browse, &QPushButton::clicked, &dialog, [&] {
        const QString file = QFileDialog::getOpenFileName(
            &dialog, QObject::tr("Select GIF"), QString(), QObject::tr("GIF images (*.gif)"));
        if (file.isEmpty())
            return;
        chosen = gifs.key(file, file);
        dialog.accept();
    });

    if (dialog.exec() != QDialog::Accepted)
        return false;

    *result = chosen;
    return true;
}

} // namespace

QGifButtonTaskMenu::QGifButtonTaskMenu(QGifButton *button, QObject *parent)
    : QObject(parent)
    , m_button(button)
{
    const QStringList titles = {
        tr("Default GIF..."), tr("Hover GIF..."), tr("Pressed GIF..."), tr("Active GIF...")
};

for (int i = 0; i < QGifButton::StateCount; ++i) {
    auto *action = new QAction(titles.at(i), this);
    connect(action, &QAction::triggered, this, [this, i] { editGif(i); });
    m_actions.append(action);
}
}

QAction *QGifButtonTaskMenu::preferredEditAction() const
{
    return m_actions.isEmpty() ? nullptr : m_actions.first();
}

QList<QAction *> QGifButtonTaskMenu::taskActions() const
{
    return m_actions;
}

void QGifButtonTaskMenu::editGif(int stateIndex)
{
    if (!m_button)
        return;

    const auto state = static_cast<QGifButton::State>(stateIndex);
    const QString propertyName = QGifButton::gifPropertyName(state);
    const QString current = m_button->gifPath(state);

    auto *form = QDesignerFormWindowInterface::findFormWindow(m_button);

    QString path;
    if (!pickGifPath(m_button, form, current, &path))
        return;

    if (form && form->cursor())
        form->cursor()->setWidgetProperty(m_button, propertyName, path);
    else
        m_button->setGifPath(state, path);
}

QGifButtonExtensionFactory::QGifButtonExtensionFactory(QExtensionManager *parent)
    : QExtensionFactory(parent)
{}

QObject *QGifButtonExtensionFactory::createExtension(QObject *object, const QString &iid,
                                                     QObject *parent) const
{
    if (iid != Q_TYPEID(QDesignerTaskMenuExtension))
        return nullptr;

    if (auto *button = qobject_cast<QGifButton *>(object))
        return new QGifButtonTaskMenu(button, parent);

    return nullptr;
}