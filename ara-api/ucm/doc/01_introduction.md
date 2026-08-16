Introduction {#introduction}
============================

This document describes the design (approach and decisions) of the Functional Cluster Update and Configuration Management for AUTOSAR's Adaptive Platform Demonstrator.

The decisions taken for the AUTOSAR Adaptive Platform Demonstrator may not apply other implementations as the standard is defined by the specifications. Nevertheless, the Demonstrator may supplement and ease the understanding of the specifications.

This implementation of Update and Configuration Management software provides a complete and well-documented reference implementation that is meant to be used in prototype projects as well as a basis for production-grade implementations. The main goal here was to provide proof of concepts for Update and Configuration Management features specified in the Update and Configuration Management specification of AUTOSAR Adaptive. Optimization for memory consumption and speed have been considered but they
haven't played a major role in overall software design and implementation. More than that, no static or dynamic code analysis has been performed, therefore any series production project deriving form this implementation, will have to further fulfill the safety constraints described in the industry standards.

# Known limitations {#known_limitations}

Limitations of the Demonstrator implementation of the Functional Cluster.

The following is the current implementation status of the requirments.

| UptraceID |Implementation Status |
|---------------|-------------| 
| SWS_UCM_00001 | Implemented | 
| SWS_UCM_00003 | Partially Implemented | 
| SWS_UCM_00004 | Implemented | 
| SWS_UCM_00005 | Implemented | 
| SWS_UCM_00007 | Implemented | 
| SWS_UCM_00008 | Implemented | 
| SWS_UCM_00009 | Not Implemented | 
| SWS_UCM_00010 | Implemented | 
| SWS_UCM_00017 | Implemented | 
| SWS_UCM_00018 | Implemented | 
| SWS_UCM_00019 | Implemented | 
| SWS_UCM_00020 | Implemented | 
| SWS_UCM_00021 | Implemented | 
| SWS_UCM_00022 | Implemented | 
| SWS_UCM_00024 | Implemented | 
| SWS_UCM_00025 | Partially Implemented | 
| SWS_UCM_00026 | Partially Implemented | 
| SWS_UCM_00028 | Not Implemented | 
| SWS_UCM_00029 | Implemented | 
| SWS_UCM_00030 | Implemented | 
| SWS_UCM_00069 | Implemented | 
| SWS_UCM_00075 | Implemented | 
| SWS_UCM_00080 | Implemented | 
| SWS_UCM_00081 | Implemented | 
| SWS_UCM_00083 | Implemented | 
| SWS_UCM_00084 | Implemented | 
| SWS_UCM_00085 | Implemented | 
| SWS_UCM_00086 | Not Implemented | 
| SWS_UCM_00087 | Implemented | 
| SWS_UCM_00088 | Implemented | 
| SWS_UCM_00092 | Implemented | 
| SWS_UCM_00098 | Implemented | 
| SWS_UCM_00099 | Implemented | 
| SWS_UCM_00100 | Partially Implemented | 
| SWS_UCM_00101 | Partially Implemented | 
| SWS_UCM_00103 | Partially Implemented | 
| SWS_UCM_00103 | Implemented | 
| SWS_UCM_00104 | Implemented | 
| SWS_UCM_00107 | Implemented | 
| SWS_UCM_00110 | Implemented | 
| SWS_UCM_00111 | Implemented | 
| SWS_UCM_00112 | Implemented | 
| SWS_UCM_00115 | Implemented | 
| SWS_UCM_00122 | Implemented | 
| SWS_UCM_00126 | Implemented | 
| SWS_UCM_00127 | Implemented | 
| SWS_UCM_00130 | Implemented | 
| SWS_UCM_00137 | Implemented | 
| SWS_UCM_00140 | Implemented | 
| SWS_UCM_00145 | Implemented | 
| SWS_UCM_00146 | Implemented | 
| SWS_UCM_00147 | Implemented | 
| SWS_UCM_00148 | Implemented | 
| SWS_UCM_00149 | Implemented | 
| SWS_UCM_00150 | Implemented | 
| SWS_UCM_00151 | Partially Implemented | 
| SWS_UCM_00152 | Implemented | 
| SWS_UCM_00153 | Implemented | 
| SWS_UCM_00154 | Implemented | 
| SWS_UCM_00155 | Implemented | 
| SWS_UCM_00157 | Implemented | 
| SWS_UCM_00158 | Partially Implemented | 
| SWS_UCM_00160 | Implemented | 
| SWS_UCM_00161 | Implemented | 
| SWS_UCM_00162 | Implemented | 
| SWS_UCM_00163 | Implemented | 
| SWS_UCM_00164 | Implemented | 
| SWS_UCM_00165 | Implemented | 
| SWS_UCM_00166 | Implemented | 
| SWS_UCM_00168 | Implemented | 
| SWS_UCM_00169 | Implemented | 
| SWS_UCM_00184 | Implemented | 
| SWS_UCM_00185 | Implemented | 
| SWS_UCM_00190 | Implemented | 
| SWS_UCM_00191 | Implemented | 
| SWS_UCM_00192 | Implemented | 
| SWS_UCM_00193 | Implemented | 
| SWS_UCM_00194 | Implemented | 
| SWS_UCM_00195 | Implemented | 
| SWS_UCM_00196 | Implemented | 
| SWS_UCM_00197 | Implemented | 
| SWS_UCM_00198 | Implemented | 
| SWS_UCM_00199 | Implemented | 
| SWS_UCM_00200 | Implemented | 
| SWS_UCM_00203 | Implemented | 
| SWS_UCM_00204 | Implemented | 
| SWS_UCM_00205 | Implemented | 
| SWS_UCM_00206 | Implemented | 
| SWS_UCM_00208 | Implemented | 
| SWS_UCM_00210 | Implemented | 
| SWS_UCM_00212 | Implemented | 
| SWS_UCM_00213 | Implemented | 
| SWS_UCM_00214 | Implemented | 
| SWS_UCM_00215 | Implemented | 
| SWS_UCM_00216 | Implemented | 
| SWS_UCM_00218 | Implemented | 
| SWS_UCM_00219 | Implemented | 
| SWS_UCM_00220 | Implemented | 
| SWS_UCM_00234 | Implemented | 
| SWS_UCM_00235 | Implemented | 
| SWS_UCM_00236 | Partially Implemented | 
| SWS_UCM_00237 | Implemented | 
| SWS_UCM_00239 | Implemented | 
| SWS_UCM_00240 | Implemented | 
| SWS_UCM_00241 | Implemented | 
| SWS_UCM_00242 | Partially Implemented | 
| SWS_UCM_00243 | Implemented | 
| SWS_UCM_00245 | Partially Implemented | 
| SWS_UCM_00259 | Implemented | 
| SWS_UCM_00261 | Implemented | 
| SWS_UCM_00263 | Implemented | 
| SWS_UCM_01003 | Implemented | 
| SWS_UCM_01005 | Implemented | 
| SWS_UCM_01011 | Implemented | 
| SWS_UCM_01013 | Implemented | 
| SWS_UCM_01014 | Implemented | 
| SWS_UCM_01015 | Implemented | 
| SWS_UCM_01016 | Implemented | 
| SWS_UCM_01017 | Partially Implemented |
| SWS_UCM_01018 | Partially Implemented |
| SWS_UCM_01019 | Partially Implemented |
| SWS_UCM_01020 | Partially Implemented |
| SWS_UCM_01101 | Partially Implemented | 
| SWS_UCM_01103 | Implemented | 
| SWS_UCM_01105 | Implemented | 
| SWS_UCM_01107 | Not Implemented | 
| SWS_UCM_01107 | Not Implemented | 
| SWS_UCM_01109 | Partially Implemented | 
| SWS_UCM_01110 | Not Implemented |
| SWS_UCM_01117 | Implemented | 
| SWS_UCM_01118 | Implemented | 
| SWS_UCM_01119 | Implemented | 
| SWS_UCM_01120 | Implemented | 
| SWS_UCM_01121 | Implemented | 
| SWS_UCM_01125 | Implemented | 
| SWS_UCM_01126 | Implemented | 
| SWS_UCM_01127 | Implemented | 
| SWS_UCM_01129 | Implemented | 
| SWS_UCM_01130 | Implemented | 
| SWS_UCM_01131 | Partially Implemented | 
| SWS_UCM_01132 | Partially Implemented | 
| SWS_UCM_01133 | Partially Implemented | 
| SWS_UCM_01134 | Implemented | 
| SWS_UCM_01135 | Partially Implemented | 
| SWS_UCM_01201 | Implemented | 
| SWS_UCM_01203 | Partially Implemented |
| SWS_UCM_01204 | Partially Implemented |
| SWS_UCM_01205 | Partially Implemented |
| SWS_UCM_01207 | Implemented | 
| SWS_UCM_01209 | Implemented | 
| SWS_UCM_01212 | Partially Implemented | 
| SWS_UCM_01214 | Partially Implemented | 
| SWS_UCM_01215 | Partially Implemented |
| SWS_UCM_01216 | Implemented | 
| SWS_UCM_01217 | Implemented | 
| SWS_UCM_01218 | Partially Implemented | 
| SWS_UCM_01219 | Partially Implemented | 
| SWS_UCM_01220 | Partially Implemented | 
| SWS_UCM_01221 | Partially Implemented | 
| SWS_UCM_01222 | Implemented | 
| SWS_UCM_01227 | Partially Implemented | 
| SWS_UCM_01228 | Partially Implemented | 
| SWS_UCM_01229 | Partially Implemented | 
| SWS_UCM_01234 | Implemented |
| SWS_UCM_01236 | Implemented |
| SWS_UCM_01239 | Implemented |
| SWS_UCM_01240 | Implemented | 
| SWS_UCM_01241 | Partially Implemented | 
| SWS_UCM_01242 | Partially Implemented | 
| SWS_UCM_01243 | Partially Implemented | 
| SWS_UCM_01244 | Partially Implemented |
| SWS_UCM_01246 | Partially Implemented | 
| SWS_UCM_01247 | Implemented | 
| SWS_UCM_01248 | Implemented | 
| SWS_UCM_01265 | Implemented | 
| SWS_UCM_01266 | Implemented 7
| SWS_UCM_01268 | Partially Implemented |
| SWS_UCM_01268 | Partially Implemented |
| SWS_UCM_01269 | Partially Implemented |
| SWS_UCM_01270 | Partially Implemented |
| SWS_UCM_01271 | Partially Implemented |
| SWS_UCM_01272 | Implemented |
| SWS_UCM_01273 | Partially Implemented | 
| SWS_UCM_01274 | Implemented |
| SWS_UCM_01275 | Implemented |
| SWS_UCM_01301 | Partially Implemented |
| SWS_UCM_01302 | Partially Implemented |
| SWS_UCM_01303 | Partially Implemented |
| SWS_UCM_01305 | Partially Implemented |
| SWS_UCM_01306 | Implemented |
| SWS_UCM_01307 | Partially Implemented |
| SWS_UCM_01308 | Partially Implemented |


