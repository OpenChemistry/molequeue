/******************************************************************************

  This source file is part of the MoleQueue project.

  Copyright 2012 Kitware, Inc.

  This source code is released under the New BSD License, (the "License").

  Unless required by applicable law or agreed to in writing, software
  distributed under the License is distributed on an "AS IS" BASIS,
  WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
  See the License for the specific language governing permissions and
  limitations under the License.

******************************************************************************/

#include "openwithpatternmodel.h"

#include <QtCore/QRegularExpression>

namespace MoleQueue
{

OpenWithPatternModel::OpenWithPatternModel(QObject *parentObject) :
  QAbstractItemModel(parentObject)
{
}

int OpenWithPatternModel::rowCount(const QModelIndex &) const
{
  if (m_regexps.isEmpty())
    return 0;

  return m_regexps.size();
}

int OpenWithPatternModel::columnCount(const QModelIndex &) const
{
  if (m_regexps.isEmpty())
    return 0;

  return COLUMN_COUNT;
}

QVariant OpenWithPatternModel::data(const QModelIndex &ind, int role) const
{
  if ((role != Qt::DisplayRole && role != Qt::EditRole &&
       role != Qt::CheckStateRole && role != ComboIndexRole) ||
      !indexIsValid(ind))
    return QVariant();

  QRegularExpression regexp = m_regexps[ind.row()].regexp;
  PatternType regexpType = m_regexps[ind.row()].regexpType;

  if (role == Qt::CheckStateRole) {
    if (ind.column() == CaseSensitivityCol) {
      return regexp.patternOptions().testFlag(
               QRegularExpression::CaseInsensitiveOption)
               ? Qt::Unchecked
               : Qt::Checked;
    }
    else {
      return QVariant();
    }
  }

  if (role == ComboIndexRole) {
    if (ind.column() == PatternTypeCol) {
      if (regexpType == RegExp)
        return static_cast<int>(RegExp);
      else
        return static_cast<int>(WildCard);
    }
  }

  switch (static_cast<ColumnType>(ind.column())) {
    case PatternCol:
      return regexp.pattern();
    case PatternTypeCol:
      if (regexpType == RegExp)
        return tr("RegExp");
      else
        return tr("WildCard");
    case CaseSensitivityCol:
      if (role == Qt::DisplayRole) {
        return regexp.patternOptions().testFlag(
                 QRegularExpression::CaseInsensitiveOption)
                 ? tr("Insensitive", "Case insensitive")
                 : tr("Sensitive", "Case sensitive");
      } else {
        return !regexp.patternOptions().testFlag(
          QRegularExpression::CaseInsensitiveOption);
      }

    default:
      // Should not happen...
      return QVariant();
  }
}

bool OpenWithPatternModel::setData(const QModelIndex &ind,
                                   const QVariant &value, int role)
{
  if ((role != Qt::EditRole && role != Qt::CheckStateRole) ||
      !indexIsValid(ind)) {
    return false;
  }

  Pattern pattern = m_regexps[ind.row()];

  if (role == Qt::CheckStateRole) {
    if (value.canConvert<int>()) {
      Qt::CheckState state = static_cast<Qt::CheckState>(value.toInt());
      if (ind.column() == CaseSensitivityCol) {
        if (state != Qt::Checked)
          pattern.regexp.setPatternOptions(
            QRegularExpression::CaseInsensitiveOption);
        emit dataChanged(ind, ind);
        return true;
      }
    }
    if (value.canConvert<bool>()) {
      if (ind.column() == CaseSensitivityCol) {
        if (!value.toBool())
          pattern.regexp.setPatternOptions(
            QRegularExpression::CaseInsensitiveOption);
        emit dataChanged(ind, ind);
        return true;
      }
    } else {
      return false;
    }
  }

  switch (static_cast<ColumnType>(ind.column())) {
  case PatternCol:
    if (value.canConvert<QString>()) {
      if (pattern.regexpType == WildCard)
        pattern.regexp.setPattern(
          QRegularExpression::wildcardToRegularExpression(value.toString()));
      else
        pattern.regexp.setPattern(value.toString());
    }
    else {
      return false;
    }

  case PatternTypeCol:
    if (value.typeId() == QMetaType::QString) {
      QString str = value.toString().simplified();
      if (!str.isEmpty()) {
        QChar firstChar = str.at(0).toLower();
        if (firstChar == QChar('w')) {
          pattern.regexpType = WildCard;
          emit dataChanged(ind, ind);
          return true;
        }
        else if (firstChar == QChar('r')) {
          pattern.regexpType = RegExp;
          emit dataChanged(ind, ind);
          return true;
        }
      }
    }
    else if (value.canConvert<int>()) {
      switch (static_cast<OpenWithPatternModel::PatternType>(value.toInt())) {
      case OpenWithPatternModel::WildCard:
        pattern.regexpType = WildCard;
        emit dataChanged(ind, ind);
        return true;
      case OpenWithPatternModel::RegExp:
        pattern.regexpType = RegExp;
        emit dataChanged(ind, ind);
        return true;
      default:
        return false;
      }
    }
    return false;

  case CaseSensitivityCol:
    if (value.canConvert<bool>()) {
      if (!value.toBool())
        pattern.regexp.setPatternOptions(
          QRegularExpression::CaseInsensitiveOption);
      emit dataChanged(ind, ind);
      return true;
    }
    return false;
  default:
    // Should not happen...
    return false;
  }
}

QVariant OpenWithPatternModel::headerData(
    int section, Qt::Orientation orientation, int role) const
{
  if (m_regexps.isEmpty() || orientation != Qt::Horizontal || role != Qt::DisplayRole ||
      section < 0 || section >= COLUMN_COUNT)
    return QVariant();

  switch (static_cast<ColumnType>(section)) {
  case PatternCol:
    return tr("Pattern");
  case PatternTypeCol:
    return tr("Type");
  case CaseSensitivityCol:
    return tr("Case Sensitive");
  default:
    // Should not happen...
    return QVariant();
  }

}

bool OpenWithPatternModel::insertRows(int row, int count, const QModelIndex &)
{
  beginInsertRows(QModelIndex(), row, row + count - 1);

  for (int i = 0; i < count; ++i) {
    QRegularExpression newRegExp(
      QRegularExpression::wildcardToRegularExpression("*.*"),
      QRegularExpression::CaseInsensitiveOption);
    m_regexps.insert(row, Pattern{ newRegExp, WildCard });
  }

  endInsertRows();
  return true;
}

bool OpenWithPatternModel::removeRows(int row, int count,
                                      const QModelIndex &)
{
  if (m_regexps.isEmpty())
    return false;

  beginRemoveRows(QModelIndex(), row, row + count - 1);

  for (int i = 0; i < count; ++i)
    m_regexps.removeAt(row);

  endRemoveRows();
  return true;
}

Qt::ItemFlags OpenWithPatternModel::flags(const QModelIndex &ind) const
{
  Qt::ItemFlags result;
  if (ind.column() == CaseSensitivityCol)
    result |= Qt::ItemIsUserCheckable;
  else
    result |= Qt::ItemIsEditable;

  result |= static_cast<Qt::ItemFlags>(Qt::ItemIsSelectable|Qt::ItemIsEnabled);
  return result;
}

void OpenWithPatternModel::setRegExps(QList<QRegularExpression> *regexps)
{
  if (!regexps)
    return;

  if (std::equal(m_regexps.begin(), m_regexps.end(), regexps->cbegin(),
                 regexps->cend(),
                 [](const Pattern p, const QRegularExpression& r) {
                   return p.regexp == r;
                 }))
    return;

  beginResetModel();
  m_regexps.clear();
  for (const QRegularExpression r : *regexps) {
    m_regexps.append(Pattern{ r, RegExp });
  }
  m_regexps.squeeze();
  endResetModel();
}

bool OpenWithPatternModel::indexIsValid(const QModelIndex &ind) const
{
  return (!m_regexps.isEmpty() && ind.isValid() &&
          ind.row() >= 0 && ind.row() < m_regexps.size() &&
          ind.column() >= 0 && ind.column() < COLUMN_COUNT);
}

} // end namespace MoleQueue
