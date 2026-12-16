"""Совместимость схемы разметки / Markup schema compatibility."""
from xml.etree import ElementTree as ET
from compat_schema_02 import reviewed_addition

XSD = "{http://www.w3.org/2001/XMLSchema}"
# Исправления сравнений xs:boolean между 0.2 и 0.3 / Typed boolean fixes between 0.2 and 0.3
BOOLEAN_FIXES = {
    "not(@virtual = 'true' or @virtual = '1') or exists(@items)": "not(@virtual = true()) or exists(@items)",
    "not(@collapsed = 'true') or @collapse != 'none'": "not(@collapsed = true()) or @collapse != 'none'",
    "not((@required = 'true' or @required = '1') and exists(@default))":
        "not(@required = true() and exists(@default))",
}
WEBVIEW_EXTENSION = "schema/WebViewType/complexContent/extension"
PLAIN_ACTION_PATTERN = "schema/PlainAction/union/simpleType/restriction/pattern"
TOAST_ACTION_PATTERN = "|gran:showToast(:.*)?"
LAYOUT_ACTION_PREFIX = "gran:layout:(create|rebind|dismiss|"
INSPECTOR_ACTIONS = "inspectNode|refreshTree|refreshGpu|xpath|attributeRead|attributeSet|attributeRemove|"


def identity(node):
    return node.tag, node.get("name"), node.get("ref")


def addition(parent, child):
    if child.tag == XSD + "attribute":
        return (parent.find(XSD + "anyAttribute") is None and child.get("use", "optional") == "optional"
                and child.get("default") is None and child.get("fixed") is None)
    if child.tag == XSD + "element":
        return parent.tag in (XSD + "choice", XSD + "schema") or (
            parent.tag in (XSD + "sequence", XSD + "all") and child.get("minOccurs") == "0")
    return parent.tag == XSD + "schema" and child.tag in (XSD + "simpleType", XSD + "complexType")


def reviewed_webview_group(path, old, new, before, node):
    return (path == WEBVIEW_EXTENSION and old.get("base") == "ElementBase"
            and all(child.tag in (XSD + "attribute", XSD + "assert") for child in before)
            and node.tag == XSD + "group"
            and node.attrib == {"ref": "UiElement", "minOccurs": "0", "maxOccurs": "unbounded"}
            and sum(child.tag == XSD + "group" for child in new) == 1)


def compare(old, new, strict, boolean_fixes, path="schema", *, webview_transition=False):
    attrs = dict(old.attrib)
    transition = boolean_fixes and not strict
    if not strict and path == PLAIN_ACTION_PATTERN:
        old_pattern, new_pattern = old.get("value", ""), new.get("value", "")
        inspector_pattern = old_pattern.replace(LAYOUT_ACTION_PREFIX, LAYOUT_ACTION_PREFIX + INSPECTOR_ACTIONS, 1)
        if ((transition and new_pattern.startswith(old_pattern + "|"))
                or (old_pattern and new_pattern == old_pattern + TOAST_ACTION_PATTERN)
                or (inspector_pattern != old_pattern and new_pattern in (
                    inspector_pattern, inspector_pattern + TOAST_ACTION_PATTERN))):
            attrs["value"] = new_pattern
    if boolean_fixes and old.tag == XSD + "assert" and BOOLEAN_FIXES.get(old.get("test")) == new.get("test"):
        attrs["test"] = new.get("test")
    if identity(old) != identity(new) or attrs != new.attrib:
        raise ValueError(f"XSD {path}: {old.attrib} -> {new.attrib}")
    before = [node for node in old if node.tag != XSD + "annotation"]
    index = 0
    for node in new:
        if node.tag == XSD + "annotation":
            continue
        if transition and reviewed_addition(path, node):
            continue
        label = path + "/" + (node.get("name") or node.tag.removeprefix(XSD))
        # В старой схеме Tabs одна проверка стояла перед группой атрибутов.
        # The legacy Tabs schema placed one assertion before the attribute group.
        if (not strict and path == "schema/TabsType/complexContent/extension"
                and node.tag == XSD + "attributeGroup" and node.attrib == {"ref": "StackAttributes"}
                and index + 1 < len(before) and before[index].tag == XSD + "assert"
                and identity(before[index + 1]) == identity(node)):
            before[index], before[index + 1] = before[index + 1], before[index]
        if index < len(before) and identity(before[index]) == identity(node):
            compare(before[index], node, strict, boolean_fixes, label, webview_transition=webview_transition)
            index += 1
        elif (not strict and path == "schema/CustomizationPermission/restriction"
              and index == len(before) and node.tag == XSD + "enumeration"
              and node.attrib == {"value": "attributes"}
              and sum(item.tag == node.tag and item.attrib == node.attrib for item in new) == 1):
            continue
        elif strict or not (addition(new, node) or (
                webview_transition and reviewed_webview_group(path, old, new, before, node))):
            raise ValueError(f"XSD {label}: unexpected declaration {node.attrib}")
    if index < len(before):
        raise ValueError(f"XSD {path}: missing declaration {before[index].attrib}")
