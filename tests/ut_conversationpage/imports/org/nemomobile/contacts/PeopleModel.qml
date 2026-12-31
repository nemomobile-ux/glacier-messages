// SPDX-FileCopyrightText: 2026 Nemo Mobile contributors
// SPDX-License-Identifier: BSD-3-Clause

import QtQuick

// No contacts
ListModel {
    enum FilterType { FilterNone, FilterAll }
    enum RequiredProperty { NoPropertyRequired, PhoneNumberRequired }
    enum SearchableProperty { NoPropertySearchable, PhoneNumberSearchable }
    property int filterType
    property string filterPattern
    property int requiredProperty
    property int searchableProperty
}
