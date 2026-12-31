// SPDX-FileCopyrightText: 2026 Nemo Mobile contributors
// SPDX-License-Identifier: BSD-3-Clause

import QtQuick

// The constants and values of the real type that the conversation page uses
QtObject {
    enum PhoneSubType { PhoneSubTypeLandline, PhoneSubTypeMobile }
    enum Label { NoLabel, HomeLabel, WorkLabel }
    property string displayLabel
    property var phoneDetails: []
}
