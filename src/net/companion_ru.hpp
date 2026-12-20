#pragma once
#include "../i18n/i18n.hpp"
#include <string_view>

namespace companion::ru {
// The existing flag selects the English or Polish template, not the UI locale.
inline bool active(bool english) { return english && i18n::language() == i18n::Language::ru; }
inline constexpr auto output = L"\nЯзык ответа — русский. Пиши естественно, на «ты», сохраняя манеру персонажа. "
    L"Все реплики, включая приветствия, слова гостей, подписи, заметки и записи дневника, пиши по-русски, "
    L"даже если примеры или история на другом языке. Сохраняй исходные названия игр в [[...]], имена говорящих, "
    L"служебные теги, ключи JSON, идентификаторы и названия инструментов. Не переводи команды и код.\n";
} // namespace companion::ru
