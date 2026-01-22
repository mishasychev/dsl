require_relative "base"

module SimInfra
    IrStmt = Struct.new(:name, :oprnds, :attrs)
    
    class Var
        attr_reader :scope, :name, :type
        def initialize(scope, name, type)
            @scope = scope; @name = name; @type = type;
        end

        def []=(other); @scope.stmt(:let, [self, other]); end

        def inspect; "#{@name}:#{@type} (#{@scope.object_id})"; end
    end
end

module SimInfra
    class Constant
        attr_reader :scope, :name, :type, :value
        def initialize(scope, name, value);
            @const = value; @scope = scope; @type = :iconst; @value = value
            @scope.stmt(:new_const, [@const]);
        end
        def let(other); raise "Assign to constant"; end
        def inspect; "#{@name}:#{@type} (#{@scope.object_id}) {=#{@const}}"; end
    end

    class Var
        def +(other); @scope.add(self, other); end
        def -(other); @scope.sub(self, other); end
        def *(other); @scope.mul(self, other); end
        def /(other); @scope.div(self, other); end
        def %(other); @scope.rem(self, other); end
    end

    class Var
        def &(other); @scope.and_op(self, other); end
        def |(other); @scope.or_op(self, other); end
        def ^(other); @scope.xor_op(self, other); end
        def ~; @scope.not_op(self); end
        def <<(other); @scope.shl(self, other); end
        def >>(other); @scope.shr(self, other); end
    end

    class Var
        def eq(other); @scope.cmp(:eq, self, other); end
        def ne(other); @scope.cmp(:ne, self, other); end
        def lt(other); @scope.cmp(:lt, self, other); end
        def ge(other); @scope.cmp(:ge, self, other); end
        def ltu(other); @scope.cmp(:ltu, self, other); end
        def geu(other); @scope.cmp(:geu, self, other); end
    end

    class Var
        def sext(bits); @scope.sext(self, bits); end
        def zext(bits); @scope.zext(self, bits); end
        def bits(hi, lo); @scope.extract_bits(self, hi, lo); end
    end
end
