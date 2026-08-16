## TOC
1. Folder structure
2. Implemented features
3. Known limitations


## 1. Folder structure

This C++ code intends to show the *Diagnostic Management* demonstator.
The folder structure is:

	diag
        ├── arxmls
        │   └── files
        │       └── manifests
        └── diagnostic-manager
	    ├── doc
	    │   ├── images
	    │   └── lib_dm_common_example
	    │       └── my_dm_common_example_project
	    ├── files
	    │   ├── etc
	    │   └── templates
	    ├── include
	    │   ├── private
	    │   │   ├── common
	    │   │   │   └── exception
	    │   │   ├── dcm
	    │   │   │   ├── connection
	    │   │   │   ├── conversation
	    │   │   │   └── service
	    │   │   │       └── processors
	    │   │   ├── test
	    │   │   └── uds_transport
	    │   └── public
	    │       └── ara
	    │           └── diag
	    │               └── uds_transport
	    └── src
	        ├── common
	        │   ├── common
	        │   └── dcm
	        │       ├── connection
	        │       └── service
	        ├── diagnostic-manager
	        │   ├── common
	        │   ├── dcm
	        │   │   ├── connection
	        │   │   ├── conversation
	        │   │   ├── service
	        │   │   │   └── processors
	        │   │   └── service_skeleton
	        │   └── dem
	        │       ├── condition
	        │       ├── config
	        │       ├── events
	        │       │   └── event_related_data
	        │       ├── opcycle
	        │       ├── service_skeleton
	        │       └── types
	        ├── plugins
	        │   ├── dcm_calculator_plugin_typed
	        │   │   └── handler
	        │   ├── dummy_middleware
	        │   │   ├── example_application
	        │   │   └── middleware
	        │   ├── plugin_template
	        │   └── raw_uds
	        │       └── handler
	        ├── stubs
	        └── test
	    	├── canoe
	    	│   └── capl-tests
	    	├── common
	    	│   └── wrapped_diagnostic_manager_plugin_factory_test_dummy_plugin
	    	├── dcm
	    	├── dem
	    	└── plugins
	                ├── dcm_calculator_plugin_typed
	                ├── dummy_middleware
	                └── plugin_template

*  Folder `diagnostic-manager/doc` contains the documentation of all implemented classes.
*  Folder `diagnostic-manager/files/etc` contains the *Diagnostic Manager* configuration files.
*  Folder `arxmls/files/manifests` contains the *Diagnostic Manager* service manifest files (arxml).
*  Folder `diagnostic-manager/include` contains the headers for *Diagnostic Manager* (both private and public).
*  Folder `diagnostic-manager/src/diagnostic-manager` contains source files for the *Diagnostic Manager* application.
*  Folder `diagnostic-manager/src/plugins` contains the *Diagnostic Manager* plugins.
*  Folder `diagnostic-manager/src/test` contains unit tests for all implemented classes.


## 2. Implemented features

The list of implemented features can be found in the "Demonstrator Design of Functional Cluster Diagnostics" document (especially in chapter 2.2 "Design approach/Design principles").


## 3. Known limitations

The list of known limitations can be found in chapter "1.1 Known limitations" of the "Demonstrator Design of Functional Cluster Diagnostics" document.
