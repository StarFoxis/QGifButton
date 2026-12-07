#include "qgifbuttonplugin.h"
#include "qgifbutton.h"
#include "qgifbuttontaskmenu.h"

#include <QDesignerFormEditorInterface>
#include <QExtensionManager>

#include <QFile>
#include <QIcon>
#include <QString>
#include <QtPlugin>

QGifButtonPlugin::QGifButtonPlugin(QObject *parent)
    : QObject(parent)
{}

void QGifButtonPlugin::initialize(QDesignerFormEditorInterface *core)
{
    if (m_initialized)
        return;

    QExtensionManager *manager = core->extensionManager();
    manager->registerExtensions(new QGifButtonExtensionFactory(manager),
                                Q_TYPEID(QDesignerTaskMenuExtension));

    m_initialized = true;
}

bool QGifButtonPlugin::isInitialized() const
{
    return m_initialized;
}

QWidget *QGifButtonPlugin::createWidget(QWidget *parent)
{
    auto *button = new QGifButton(parent);
    button->setCheckable(true);
    return button;
}

QString QGifButtonPlugin::name() const
{
    return QStringLiteral("QGifButton");
}

QString QGifButtonPlugin::group() const
{
    return QStringLiteral("My Widgets");
}

QIcon QGifButtonPlugin::icon() const
{
    return QIcon(QStringLiteral(":/icons/qgifbutton_32.png"));
}

QString QGifButtonPlugin::toolTip() const
{
    return QStringLiteral("");
}

QString QGifButtonPlugin::whatsThis() const
{
    return QStringLiteral("");
}

bool QGifButtonPlugin::isContainer() const
{
    return false;
}

QString QGifButtonPlugin::domXml() const
{
    return QStringLiteral(R"(<widget class="QGifButton" name="gifButton">
 <property name="geometry">
  <rect>
   <x>0</x>
   <y>0</y>
   <width>48</width>
   <height>48</height>
  </rect>
 </property>
</widget>)");
}

QString QGifButtonPlugin::includeFile() const
{
    return QStringLiteral("qgifbutton.h");
}