#include "stdafx.h"
#include "EscapeString.h"

std::string GetString(std::string defaultText)
{
    std::string text;
    fseek(stdin, 0, SEEK_END);
    getline(std::cin, text);
    fseek(stdin, 0, SEEK_END);
    if (text.empty())
        return defaultText;
    return text;
}

void TrimLeadingWhitespace(char *str)
{
    if (str == NULL)
        return;

    char *start = str;
    while (*start && isspace((unsigned char)*start))
        start++;

    if (start != str)
        memmove(str, start, strlen(start) + 1);
}

int main()
{
    printf("File name: ");
    std::string fileName = GetString("creatures.scp");

    FILE *file = fopen(fileName.c_str(), "r");
    if (file == NULL)
    {
        printf("Failed to open file.");
        return 1;
    }

    std::ofstream skippedLines("skipped_lines.txt");
    if (!skippedLines.is_open())
        return 1;

    std::set<std::string> allColumnNames;
    std::map<int /*entry*/, std::map<std::string /*fieldName*/, std::string /*fieldValue*/>> storedData;
    int currentEntry = 0;

    printf("parsing file...\n");

    char line[1024];
    while (fgets(line, sizeof(line), file) != NULL)
    {
        TrimLeadingWhitespace(line);
        if (line[0] == '\0' || line[0] == '\n' || line[0] == '\r')
            continue;

#define SKIP_LINE { \
        if (length) \
        skippedLines << line << "\n"; \
        continue; \
        } \

        int length = strlen(line);
        if (length <= 3)
            SKIP_LINE;
        if (line[0] == '/' && line[1] == '/')
            SKIP_LINE;
        if (line[0] == '#')
            SKIP_LINE;

        if (line[0] == '[' && strstr(line, "]"))
        {
            std::string entryStr;
            for (char const c : line)
            {
                if (c == '\0' || c == '\n' || c == '\r')
                    break;

                if (isdigit(c))
                    entryStr += c;
            }

            if (entryStr.empty())
                printf("failed to read entry from line: %s\n", line);
            else
                currentEntry = atoi(entryStr.c_str());
            continue;
        }
        else if (currentEntry && strstr(line, "="))
        {
            bool readValue = false;
            std::string keyName;
            std::string value;

            for (char const c : line)
            {
                if (c == '\0' || c == '\n' || c == '\r')
                    break;

                if (c == '=')
                    readValue = true;
                else if (readValue)
                    value += c;
                else
                    keyName += c;
            }

            if (keyName.empty() || value.empty())
                SKIP_LINE;

            allColumnNames.insert(keyName);
            std::string& storedValue = storedData[currentEntry][keyName];
            if (!storedValue.empty())
                storedValue += "\n";
            storedValue += value;
            continue;
        }

        SKIP_LINE;
    }

    printf("unique entry count %llu\n", (unsigned long long)storedData.size());
    printf("unique column count %llu\n", (unsigned long long)allColumnNames.size());
    printf("exporting data...\n");

    std::ofstream exportedData("exported.sql");
    if (!exportedData.is_open())
        return 1;

    exportedData << "CREATE TABLE `table_name` (\n";
    exportedData << "	`entry` INT(10) UNSIGNED NOT NULL,\n";
    for (auto const& columnName : allColumnNames)
        exportedData << "	`" << columnName << "` TEXT NOT NULL COLLATE 'utf8_unicode_ci',\n";
    exportedData << "	PRIMARY KEY (`entry`))\n";
    exportedData << "COLLATE='utf8_unicode_ci'\n";
    exportedData << "ENGINE=MyISAM;\n\n";

    exportedData << "INSERT INTO `table_name` (`entry`";
    for (auto const& columnName : allColumnNames)
        exportedData << ", `" << columnName << "`";
    exportedData << ") VALUES\n";

    bool isFirstLine = true;
    for (auto& itrEntry : storedData)
    {
        if (isFirstLine)
            isFirstLine = false;
        else
            exportedData << ",\n";

        exportedData << "(" << itrEntry.first;
        for (auto const& columnName : allColumnNames)
            exportedData << ", '" << EscapeString(itrEntry.second[columnName]) << "'";
        exportedData << ")";
    }
    exportedData << ";\n";

    fclose(file);
    skippedLines.close();
    exportedData.close();

    printf("done");
    getchar();

    return 0;
}

