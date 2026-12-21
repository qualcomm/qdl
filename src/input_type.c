// SPDX-License-Identifier: BSD-3-Clause
/*
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 */
/*
 * Classification of the positional inputs of the flashing flow: command
 * verbs, and XML input files told apart by their root and child
 * elements.
 */
#include <ctype.h>
#include <errno.h>
#include <string.h>
#include <stdio.h>
#include <unistd.h>
#include <libxml/parser.h>
#include <libxml/tree.h>

#include "qdl.h"
#include "input_type.h"

/*
 * Whether @path could be an XML document at all, judging by its first
 * character past an optional byte order mark and white space. Binaries,
 * such as a programmer, are told apart without handing them to libxml2,
 * whose errors are reported whatever the parser options say.
 */
static bool looks_like_xml(const char *path)
{
	unsigned char buf[64];
	size_t len;
	size_t i = 0;
	FILE *fp;

	fp = fopen(path, "rb");
	if (!fp)
		return false;

	len = fread(buf, 1, sizeof(buf), fp);
	fclose(fp);

	if (len >= 3 && buf[0] == 0xef && buf[1] == 0xbb && buf[2] == 0xbf)
		i = 3;

	while (i < len && isspace(buf[i]))
		i++;

	return i < len && buf[i] == '<';
}

static int __detect_type(const char *verb, bool report)
{
	xmlNode *root;
	xmlDoc *doc;
	xmlNode *node;
	int type = QDL_FILE_UNKNOWN;

	if (!strcmp(verb, "read"))
		return QDL_CMD_READ;
	if (!strcmp(verb, "write"))
		return QDL_CMD_WRITE;
	if (!strcmp(verb, "erase"))
		return QDL_CMD_ERASE;
	if (!strcmp(verb, "flash"))
		return QDL_CMD_FLASH;
	if (!strcmp(verb, "sha256"))
		return QDL_CMD_SHA256;
	if (!strcmp(verb, "reset"))
		return QDL_CMD_RESET;

	if (access(verb, F_OK)) {
		if (report)
			ux_err("%s is not a verb and not a XML file\n", verb);
		return -EINVAL;
	}

	if (!report && !looks_like_xml(verb))
		return -EINVAL;

	doc = xmlReadFile(verb, NULL, 0);
	if (!doc) {
		if (report)
			ux_err("failed to parse XML file \"%s\"\n", verb);
		return -EINVAL;
	}

	root = xmlDocGetRootElement(doc);
	if (!xmlStrcmp(root->name, (xmlChar *)"patches")) {
		type = QDL_FILE_PATCH;
	} else if (!xmlStrcmp(root->name, (xmlChar *)"data")) {
		for (node = root->children; node ; node = node->next) {
			if (node->type != XML_ELEMENT_NODE)
				continue;
			if (!xmlStrcmp(node->name, (xmlChar *)"program") ||
			    !xmlStrcmp(node->name, (xmlChar *)"erase")) {
				type = QDL_FILE_PROGRAM;
				break;
			}
			if (!xmlStrcmp(node->name, (xmlChar *)"read")) {
				type = QDL_FILE_READ;
				break;
			}
			if (!xmlStrcmp(node->name, (xmlChar *)"ufs")) {
				type = QDL_FILE_UFS;
				break;
			}
		}
	} else if (!xmlStrcmp(root->name, (xmlChar *)"contents")) {
		type = QDL_FILE_CONTENTS;
	}

	xmlFreeDoc(doc);

	return type;
}

int detect_type(const char *verb)
{
	return __detect_type(verb, true);
}

/**
 * qdl_is_flash_input() - check if @arg is an input of a flashing run
 * @arg: positional argument
 *
 * Tells a command verb or an XML file detect_type() recognizes apart from
 * anything else, such as a programmer. Unlike detect_type(), nothing is
 * reported about an argument that is neither, as long as it does not look
 * like XML to begin with.
 *
 * Returns: true if @arg is a command verb or a known XML input file.
 */
bool qdl_is_flash_input(const char *arg)
{
	return __detect_type(arg, false) > QDL_FILE_UNKNOWN;
}

bool qdl_is_contents_xml(const char *filename)
{
	xmlNode *root;
	xmlDoc *doc;
	bool ret;

	doc = xmlReadFile(filename, NULL, XML_PARSE_NONET | XML_PARSE_NOERROR | XML_PARSE_NOWARNING);
	if (!doc)
		return false;

	root = xmlDocGetRootElement(doc);
	ret = root && !xmlStrcmp(root->name, (xmlChar *)"contents");

	xmlFreeDoc(doc);

	return ret;
}

