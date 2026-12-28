#pragma once

#include <QDir>
#include <QFileInfo>
#include <QSettings>

namespace LastUsedDirectory
{
inline QString get(const QString& key)
{
    const QSettings settings(QStringLiteral("XiangqiApp"), QStringLiteral("Preferences"));
    return settings.value(QStringLiteral("fileDialogs/") + key, QDir::homePath()).toString();
}

inline void rememberFile(const QString& key, const QString& filePath)
{
    if (filePath.isEmpty())
        return;
    QSettings settings(QStringLiteral("XiangqiApp"), QStringLiteral("Preferences"));
    settings.setValue(QStringLiteral("fileDialogs/") + key, QFileInfo(filePath).absolutePath());
}

inline void rememberDirectory(const QString& key, const QString& directoryPath)
{
    if (directoryPath.isEmpty())
        return;
    QSettings settings(QStringLiteral("XiangqiApp"), QStringLiteral("Preferences"));
    settings.setValue(QStringLiteral("fileDialogs/") + key, QDir(directoryPath).absolutePath());
}
} // namespace LastUsedDirectory
