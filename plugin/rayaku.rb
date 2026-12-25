require 'sketchup.rb'
require 'extensions.rb'
ex = SketchupExtension.new('Rayaku Render', 'rayaku/main')
ex.version = '0.1.0'
Sketchup.register_extension(ex, true)
