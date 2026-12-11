#pragma once
#include "state.hpp"
#include <QAbstractListModel>

namespace winpointer
{
class DeviceModel : public QAbstractListModel
{
	Q_OBJECT
public:
	enum Role
	{
		DeviceIdRole = Qt::UserRole + 1,
		NameRole,
		StateTextRole,
		EligibleRole,
		ConnectedRole,
		AcceleratedRole,
		ExcludedRole,
		EditableRole
	};

	explicit DeviceModel(QObject* parent = nullptr) : QAbstractListModel(parent)
	{
	}
	int rowCount(const QModelIndex& parent = {}) const override;
	QVariant data(const QModelIndex& index, int role) const override;
	QHash<int, QByteArray> roleNames() const override;
	void update(const QList<DeviceInfo>& devices, bool editable);

private:
	QList<DeviceInfo> rows;
	bool editable = false;
};
} // namespace winpointer
