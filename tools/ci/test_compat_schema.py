"""Регрессии сравнения схем / Schema comparison regressions."""
import unittest
from xml.etree import ElementTree as ET

from compat_schema import compare


def schema(body):
    return ET.fromstring(f'<xs:complexType xmlns:xs="http://www.w3.org/2001/XMLSchema">{body}</xs:complexType>')


class CompatibilityTests(unittest.TestCase):
    def test_optional_attribute(self):
        old = schema("")
        new = schema('<xs:attribute name="count" type="xs:integer"/>')
        compare(old, new, False, False)
        with self.assertRaises(ValueError):
            compare(old, new, True, False)

    def test_required_attribute(self):
        with self.assertRaises(ValueError):
            compare(schema(""), schema('<xs:attribute name="count" use="required"/>'), False, False)

    def test_wildcard_narrowing(self):
        wildcard = '<xs:anyAttribute processContents="skip"/>'
        typed = '<xs:attribute name="count" type="xs:integer"/>'
        with self.assertRaises(ValueError):
            compare(schema(wildcard), schema(typed + wildcard), False, False)

    def test_sequence_order(self):
        first = '<xs:element name="First"/>'
        last = '<xs:element name="Last"/>'
        old = schema(f"<xs:sequence>{first}{last}</xs:sequence>")
        with self.assertRaises(ValueError):
            compare(old, schema(f"<xs:sequence>{last}{first}</xs:sequence>"), False, False)

    def test_reviewed_webview_group(self):
        body = '<xs:complexContent><xs:extension base="ElementBase">{}</xs:extension></xs:complexContent>'
        group = '<xs:group ref="UiElement" minOccurs="0" maxOccurs="unbounded"/>'
        old, new = schema(body.format("")), schema(body.format(group))
        compare(old, new, False, False, "schema/WebViewType", webview_transition=True)
        for strict, path, transition in (
            (True, "schema/WebViewType", True), (False, "schema/OtherType", True),
            (False, "schema/WebViewType", False),
        ):
            with self.assertRaises(ValueError):
                compare(old, new, strict, False, path, webview_transition=transition)
        with self.assertRaises(ValueError):
            required = schema(body.format(group.replace('minOccurs="0"', 'minOccurs="1"')))
            compare(old, required, False, False, "schema/WebViewType", webview_transition=True)

    def test_unknown_extension_with_wildcard_rejects_group(self):
        body = ('<xs:complexContent><xs:extension base="WildcardBase">'
                '<xs:openContent><xs:any processContents="skip"/></xs:openContent>'
                '{}</xs:extension></xs:complexContent>')
        group = '<xs:group ref="UiElement" minOccurs="0" maxOccurs="unbounded"/>'
        with self.assertRaises(ValueError):
            compare(schema(body.format("")), schema(body.format(group)), False, False, "schema/OtherType",
                    webview_transition=True)

    def test_optional_group_does_not_replace_existing_content(self):
        old = schema('<xs:sequence><xs:element name="Existing"/></xs:sequence>')
        new = schema('<xs:group ref="Elements" minOccurs="0"/>')
        with self.assertRaises(ValueError):
            compare(old, new, False, False)

    def test_tabs_attribute_group_before_assertion(self):
        path = "schema/TabsType/complexContent/extension"
        group = '<xs:attributeGroup ref="StackAttributes"/>'
        assertion = '<xs:assert test="@items"/>'
        old, new = schema(assertion + group), schema(group + assertion)
        compare(old, new, False, False, path)
        with self.assertRaises(ValueError):
            compare(old, new, True, False, path)
        with self.assertRaises(ValueError):
            compare(old, schema(group), False, False, path)
        with self.assertRaises(ValueError):
            compare(old, schema(group + '<xs:assert test="@other"/>'), False, False, path)

    def test_release_assertion(self):
        existing = '<xs:assert test="not(contains(@value, &quot;$&quot;))"/>'
        reviewed = '<xs:assert test="not(@min) or number(@value) ge @min"/>'
        old, new = schema(existing), schema(reviewed + existing)
        compare(old, new, False, True, "schema/TokenType")
        for strict, transition, path in [(True, False, "schema/TokenType"), (False, True, "schema/Window")]:
            with self.assertRaises(ValueError):
                compare(old, new, strict, transition, path)

    def test_release_key_selector(self):
        key = ('<xs:key name="commandKey"><xs:selector xpath="Resources/Command"/>'
               '<xs:field xpath="@id"/></xs:key>')
        compare(schema(""), schema(key), False, True, "schema/Window")
        with self.assertRaises(ValueError):
            compare(schema(""), schema(key.replace("Resources/Command", ".//*")), False, True, "schema/Window")

    def test_plain_action_extension(self):
        path = "schema/PlainAction/union/simpleType/restriction/pattern"
        old = schema('<xs:pattern value="a|b"/>')[0]
        new = schema('<xs:pattern value="a|b|c"/>')[0]
        compare(old, new, False, True, path)
        with self.assertRaises(ValueError):
            compare(new, old, False, True, path)

    def test_inspector_actions_preserve_existing_commands(self):
        path = "schema/PlainAction/union/simpleType/restriction/pattern"
        actions = "inspectNode|refreshTree|refreshGpu|xpath|attributeRead|attributeSet|attributeRemove|"
        previous = "gran:layout:(create|rebind|dismiss|parameters|reset)"
        extended = previous.replace("parameters", actions + "parameters") + "|gran:showToast(:.*)?"
        old = schema(f'<xs:pattern value="{previous}"/>')[0]
        new = schema(f'<xs:pattern value="{extended}"/>')[0]
        narrowed = extended.replace("|reset", "")
        missing_reset = schema(f'<xs:pattern value="{narrowed}"/>')[0]
        compare(old, new, False, False, path)
        for strict, target, pattern in ((True, path, new), (False, "schema/Other", new),
                                       (False, path, missing_reset)):
            with self.assertRaises(ValueError):
                compare(old, pattern, strict, False, target)

    def test_attributes_permission_preserves_existing_values(self):
        path = "schema/CustomizationPermission/restriction"
        command = '<xs:enumeration value="command"/>'
        attributes = '<xs:enumeration value="attributes"/>'
        old, new = schema(command), schema(command + attributes)
        compare(old, new, False, False, path)
        for strict, target, candidate in ((True, path, new), (False, "schema/Other", new),
                                          (False, path, schema(attributes)),
                                          (False, path, schema(command + attributes * 2))):
            with self.assertRaises(ValueError):
                compare(old, candidate, strict, False, target)

    def test_toast_action_preserves_existing_pattern(self):
        path = "schema/PlainAction/union/simpleType/restriction/pattern"
        old = schema('<xs:pattern value="gran:close|gran:focus"/>')[0]
        new = schema('<xs:pattern value="gran:close|gran:focus|gran:showToast(:.*)?"/>')[0]
        compare(old, new, False, False, path)
        with self.assertRaises(ValueError):
            compare(old, new, True, False, path)
        with self.assertRaises(ValueError):
            compare(old, new, False, False, "schema/OtherType/restriction/pattern")
        with self.assertRaises(ValueError):
            changed = schema('<xs:pattern value="gran:focus|gran:showToast(:.*)?"/>')[0]
            compare(old, changed, False, False, path)


if __name__ == "__main__":
    unittest.main()
