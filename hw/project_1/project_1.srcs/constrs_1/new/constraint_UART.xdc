#ESP01 
set_property PACKAGE_PIN V12 [get_ports tx]
set_property PACKAGE_PIN W16 [get_ports rx]

set_property IOSTANDARD LVCMOS33 [get_ports tx]
set_property IOSTANDARD LVCMOS33 [get_ports rx]

#SPI - JD
set_property PACKAGE_PIN P14 [get_ports MISO]
set_property PACKAGE_PIN R14 [get_ports SCLK]
set_property PACKAGE_PIN T14 [get_ports SS[0]]

set_property IOSTANDARD LVCMOS33 [get_ports MISO]
set_property IOSTANDARD LVCMOS33 [get_ports SCLK]
set_property IOSTANDARD LVCMOS33 [get_ports SS[0]]
