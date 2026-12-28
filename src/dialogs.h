#pragma once

#include <QString>

class QWidget;

bool confirmDelete(QWidget *parent, int skin, const QString &question);
void showError(QWidget *parent, int skin, const QString &message);
