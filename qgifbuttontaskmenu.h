#ifndef QGIFBUTTONTASKMENU_H
#define QGIFBUTTONTASKMENU_H

#include <QDesignerTaskMenuExtension>
#include <QExtensionFactory>
#include <QList>

class QAction;
class QGifButton;

class QGifButtonTaskMenu : public QObject, public QDesignerTaskMenuExtension
{
    Q_OBJECT
    Q_INTERFACES(QDesignerTaskMenuExtension)

public:
    explicit QGifButtonTaskMenu(QGifButton *button, QObject *parent = nullptr);

    QAction *preferredEditAction() const override;
    QList<QAction *> taskActions() const override;

private:
    void editGif(int stateIndex);

    QGifButton *m_button = nullptr;
    QList<QAction *> m_actions;
};

class QGifButtonExtensionFactory : public QExtensionFactory
{
    Q_OBJECT

public:
    explicit QGifButtonExtensionFactory(QExtensionManager *parent = nullptr);

protected:
    QObject *createExtension(QObject *object, const QString &iid, QObject *parent) const override;
};

#endif // QGIFBUTTONTASKMENU_H