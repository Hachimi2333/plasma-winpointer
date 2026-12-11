#include "device_model.hpp"

namespace winpointer
{
namespace
{
QString deviceStateText(const DeviceInfo& d)
{
	if (!d.connected)
		return "未连接";
	if (!d.eligible)
		return "原生透传（不适用）";
	if (d.excluded)
		return "已排除（待应用或生效）";
	return d.accelerated ? "加速中" : "已就绪";
}
} // namespace

int DeviceModel::rowCount(const QModelIndex& parent) const
{
	return parent.isValid() ? 0 : rows.size();
}

QVariant DeviceModel::data(const QModelIndex& index, int role) const
{
	if (!index.isValid() || index.row() < 0 || index.row() >= rows.size())
		return {};
	const auto& d = rows.at(index.row());
	switch (role)
	{
	case DeviceIdRole:
		return d.id;
	case NameRole:
		return d.name;
	case StateTextRole:
		return deviceStateText(d);
	case EligibleRole:
		return d.eligible;
	case ConnectedRole:
		return d.connected;
	case AcceleratedRole:
		return d.accelerated;
	case ExcludedRole:
		return d.excluded;
	case EditableRole:
		return editable && d.eligible;
	default:
		return {};
	}
}

QHash<int, QByteArray> DeviceModel::roleNames() const
{
	return {{DeviceIdRole, "deviceId"},
	    {NameRole, "name"},
	    {StateTextRole, "stateText"},
	    {EligibleRole, "eligible"},
	    {ConnectedRole, "connected"},
	    {AcceleratedRole, "accelerated"},
	    {ExcludedRole, "excluded"},
	    {EditableRole, "editable"}};
}

void DeviceModel::update(const QList<DeviceInfo>& devices, bool canEdit)
{
	if (rows == devices && editable == canEdit)
		return;
	beginResetModel();
	rows = devices;
	editable = canEdit;
	endResetModel();
}
} // namespace winpointer
