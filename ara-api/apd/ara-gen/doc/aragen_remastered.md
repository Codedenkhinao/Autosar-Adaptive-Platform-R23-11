ARAGen ReMastered
=================

Overview
--------
Essentially, the generator is separated into two distinct halves:

1.  Parser
2.  Generator
    * Code generator (mainly C++)
    * Configuration generator (mainly JSON)

There exist some classes that aid the generation by acting as an
in-memory representation of the model. These classes are stored as a
collection such that generation is as simple as looping through the generation steps
and writing their output to the output file.

The split into parsing and generation segments eases changing the parser 
without affecting the generator and vice-versa as long as the API
and the intermediate data format remain unchanged.

The Generator class contains all necessary functions to generate the desired output files.
If there is the need for new output files, the template file has to be added to the template directory
and a new generation step has to be added to the generator class.

Jinja2 is used as a templating language. It allows sufficiently
complex ideas to be expressed without becoming incomprehensible.
Templates may inherit from other templates and it is possible to write macros for inclusion
in other templates, facilitating a natural structure.

1 ARXML parser design
---------------------
`lxml.objectify` is recommended as ARXML parser/deserializer because of
performance and flexibility/convenience. `lxml.etree` can be used to provide
ARXML validation against an XML Schema.

### Schema support ###
Each AUTOSAR release also contains a new AUTOSAR XML schema release with the version number increasing by one each release.
The generator uses the schema file of the corresponding AUTOSAR release.
This also means that modelling changes to new specification developments can only be integrated once the new AUTOSAR XML schema is released.

Usually, the generator supports three to four schema versions at a time.
This means that also AUTOSAR XML models dating back up to threee releases in the past are supported by the generator.
However, the generator does not support ARXML input with different XML schema versions.
If, for example, your input model consists of two AUTOSAR XML files and one is on schema X and the other on schema Y, the generator will reject this model.
This is mostly due to the unclear [validation](#input-model-validation) of such mixed models as models might differ significantly between two AUTOSAR releases.

The XML schema files are located in a dedicated subfolder of the parser folder.

### Splitable support ###

AUTOSAR annotates certain features of model elements as being `atpSplitable`, meaning that
fragments of those features can be distributed in multiple ARXML files.

The fragments of the same Splitable feature of an element are identified by specific rules.
Some example splitable elements can be found in the Annex F of the [Specification
of Manifest](https://svn.autosar.org/wsvn/repos/work/26_Standards/02_Releases/30_AP/R22-11/MethodologyAndManifests/AUTOSAR_TPS_ManifestSpecification.pdf)
together with a further pointer to the [Generic Structure Template](https://svn.autosar.org/repos/work/26_Standards/02_Releases/00_FO/R22-11/MethodologyAndTemplates/AUTOSAR_TPS_GenericStructureTemplate.pdf), section 8.2, "Distribution in Multiple Physical Files"
which explains how they should be processed.

This should be considered in combination with the [resolving references](#resolving-references) point.

### Input model validation ###

The merged input model from all the input ARXML files, taking into account [Splitable](#splitable-support) elements,
is evaluated and validated prior to actual generation. This is done within the class LxmlPreParser.

### Architectural considerations ###
As already mentioned in section [Schema support](#schema-support), each AUTOSAR release comes with a new XML schema version.
As different releases may and will differ in certain aspects of the modeling, each XML schema needs a new support for parsing the XML model.
However, we want to reuse as much as code as possible over the various schema releases.

The parser is split into several parts.
The parser for each schema version inherits from the next older parser version.
The oldest supported schema parser is labelled as the default parser.
This approach allows to override the parsing of model elements that are subject to change over different AUTOSAR releases
while stable and unchanged modelling can be inherited from one version to the next one.
Next to this hierarchical structure, the parser entity is also split into different functional units.
As, for example, the parsing of SoftwareCluster and SoftwarePackage attributes has next to nothing to do with other functionality
such as the parsing and generation of Execution Manifest, there is a dedicated class for parsing these attributes.
The same holds for the parsing of type definitions or the network binding.
It is generally advised to refactor the parser code and split it into dedicated classes covering specific functionality in order to
improve overall readability and maintainability of the parser code.

### Constraint handling ###
The [TPS Manifest](https://svn.autosar.org/repos/work/26_Standards/02_Releases/30_AP/R22-11/MethodologyAndManifests/AUTOSAR_TPS_ManifestSpecification.pdf) contains a lot of constraints
that shall apply for AUTOSAR models.
While not all constraints are currently respected in the generator, there are already a variety of checks in place.
Most of the constraint checks are implemented in the parser classes.
If a violation is detected, the parser will throw an exception in most cases and the execution of the generator stops.
In order to provide a proper feedback to the user, the exception shall be accompanied by a proper error message, usually also mentioning the violated constraint ID.

### Resolving references ###

In projects with many references, for which resolution can be requested multiple
times, it makes sense to use a global registry to speed-up target resolution. For example, 
using a hash/dictionary (either with a language-supported implementation or with custom 
hashing functions) can greatly speed-up this operation.

### Convenient accessors for model elements ###

Due to the fact that many AUTOSAR elements contain dashes inside their names,
`lxml.objectify` cannot be used to directly access sub-elements, since dashes
lead to invalid Python syntax. E.g. to access the `shortName` of an
`Identifiable` element `e`, represented as a `SHORT-NAME` sub-element, cannot
be done as `e.SHORT-NAME`, but only as `e.__getattribute__('SHORT-NAME')`.

To work around this issue, we can use custom classes for the deserialization
of XML elements, that perform this conversion from dashes to underscores
internally, making it possible to use `e.SHORT_NAME`.

These classes are exposed to the user as subclasses of the default element
class:
```Python
class AUTOSARMapping(objectify.ObjectifiedElement):

    def __getattr__(self, item):
        return super().__getattribute__(item.replace('_', '-'))
```

Taking this approach, parser creation can be done like this:
```Python
with open(schema_file, "r") as f:
    schema = etree.XMLSchema(file=f)
    lookup = objectify.ObjectifyElementClassLookup(
        tree_class=AUTOSARMapping, empty_data_class=str)
    xml_parser = etree.XMLParser(remove_blank_text=True, schema=schema)
    xml_parser.setElementClassLookup(lookup)
```
Besides providing an `AUTOSARMapping` class instead of the
`objectify.ObjectifiedElement` class, we also ask for a Python string instead
of the `StringElement` class.

2 Generator design
------------------

### Code generator ###

The generator relies on an *Intermediate Model*, that contains all relevant information belonging to various objects representing instances of Adaptive AUTOSAR concepts, such as Service, Event, Method, Field, etc. The role of the Intermediate Model is to make the generation independent of the input format (typically ARXML), and to ensure that all information that is relevant for generation is easily available, with references and all types of mappings already being resolved to then allow the creation of the Intermediate Model objects.

Based on the Intermediate Model, *Views* are created that compute additional information (presentation logic) that is needed within the various generation steps, each of which leverages a set of Views and an underlying template.

The interaction between an Intermediate Model object, its (potentially multiple) Views and related Generator objects is illustrated by the following diagram:
![Intermediate Model, Views and Generators](images/model_views_generators.png)

Below is a more detailed diagram for the `ara::com` part of the Intermediate Model, together with the related Views and a sample Generator that leverages the Views to produce a `skeleton_<interface>.h` file.
![ara::com with Views and Generators (draft)](images/ara_com_views_generators.png)

A richer Intermediate Model is illustrated below:
![Intermediate model (draft)](images/intermediate_model.png)

A still richer, but non-exhaustive, class diagram with Model, Views and Generators is available below:
![Generator class diagram (draft)](images/generator_class_diagram.png)

As an example of how Jinja2 might be used we can consider BaseType, ImplType,
and SeriablizableObject:

BaseType:
```
#ifndef {{include_guard}}
#define {{include_guard}}

#include <cstdint>
#include <string>
#include <vector>
#include <array>
#include <map>

namespace ara {
namespace stdtypes {

typedef {{cpp_type}} {{ara_basetype}};

}
}

#endif // namespace {{include_guard}}
```

ImplType
```
#ifndef {{include_guard}}
#define {{include_guard}}

#include "ara/stdtypes/base_type_{{base_type}}"

namespace ara {
namespace stdtypes {

typedef ara::stdtypes::{{ara_basetype}} {{ara_impltype}};

}
}

#endif // namespace {{include_guard}}
```

SerializableObject
```
{% macro serializable(struct) -%}
struct {{struct.name}} {
  {%- for field in struct.fields %}
  {{field.type}} {{field.name}};
  {%- endfor %}

  using isEnumerableTag = {{struct.tag}};
  template&lt;typename F>
  void enumerate(F& fun) {
    {%- for field in struct.fields %}
    fun({{field.name}});
    {%- endfor %}
  }
};
{%- endmacro -%}
```

which may be used by importing it when generating Events, for example:
```
{% from 'SerializableObject' import serializable }
#ifndef {{include_guard}}
#define {{include_guard}}

{% for include in includes -%}
#include "{{include}}"
{% endfor -%}

{% for namespace in namespaces %}
namespace {{namespace}} {
{%- endfor %}

{{ serializable(struct=struct) }}

{% for namespace in namespaces %}
} // namespace {{namespace}}
{%- endfor %}

#endif // namespace {{include_guard}}
```

### Configuration generator ###

The usual target-format of the configuration files is JSON (e.g. the `vsomeip`/`wrsomeip` configuration, Execution, Service Instance and Machine Manifests).


### Pretty-printing of output ###

Both generated code and configuration should be pretty-printed. For C++, `clang-format` with the agreed formatting and for JSON, the agreed json formatting should be used.
