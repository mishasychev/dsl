require_relative "base"
require_relative "var"

module SimInfra
    class Scope

        include GlobalCounter
        attr_reader :tree, :vars, :parent
        
        def initialize(parent)
            @tree = []
            @vars = {}
            @parent = parent
        end

        def var(name, type)
            @vars[name] = SimInfra::Var.new(self, name, type)
            instance_eval "def #{name.to_s}(); return @vars[:#{name.to_s}]; end"
            stmt :new_var, [@vars[name]]
        end

        def add_var(name, type); var(name, type); self; end

        def resolve_const(what)
            return what if what.is_a?(Var) || what.is_a?(Constant)
            return Constant.new(self, "const_#{next_counter}", what) if what.is_a?(Integer)
            what
        end

        def binOp(a, b, op)
            a = resolve_const(a); b = resolve_const(b)
            stmt op, [tmpvar(a.type), a, b]
        end

        def add(a, b); binOp(a, b, :add); end
        def sub(a, b); binOp(a, b, :sub); end
        def mul(a, b); binOp(a, b, :mul); end
        def mulh(a, b); binOp(a, b, :mulh); end
        def mulhu(a, b); binOp(a, b, :mulhu); end
        def mulhsu(a, b); binOp(a, b, :mulhsu); end
        def div(a, b); binOp(a, b, :div); end
        def divu(a, b); binOp(a, b, :divu); end
        def rem(a, b); binOp(a, b, :rem); end
        def remu(a, b); binOp(a, b, :remu); end

        def and_op(a, b); binOp(a, b, :and); end
        def or_op(a, b); binOp(a, b, :or); end
        def xor_op(a, b); binOp(a, b, :xor); end
        def not_op(a); a = resolve_const(a); stmt :not, [tmpvar(a.type), a]; end
        
        def shl(a, b); binOp(a, b, :sll); end
        def shr(a, b); binOp(a, b, :srl); end
        def sra(a, b); binOp(a, b, :sra); end
        
        # Comparison operations - returns a condition variable
        def cmp(op, a, b)
            a = resolve_const(a); b = resolve_const(b)
            stmt :cmp, [tmpvar(:bool), a, b], { cond: op }
        end
        
        # Sign/zero extension
        def sext(val, bits)
            val = resolve_const(val)
            stmt :sext, [tmpvar(:i32), val], { bits: bits }
        end
        
        def zext(val, bits)
            val = resolve_const(val)
            stmt :zext, [tmpvar(:i32), val], { bits: bits }
        end
        
        # Bit extraction: extract bits [hi:lo] from val
        def extract_bits(val, hi, lo)
            val = resolve_const(val)
            stmt :extract, [tmpvar(:i32), val], { hi: hi, lo: lo }
        end
        
        # Control flow
        def if_stmt(cond, &then_block)
            cond = resolve_const(cond)
            then_scope = Scope.new(self)
            then_scope.instance_eval(&then_block)
            stmt :if, [cond], { then_scope: then_scope }
        end
        
        def if_else(cond, then_block, else_block)
            cond = resolve_const(cond)
            then_scope = ScopedBlock.new(self)
            then_scope.instance_eval(&then_block)
            else_scope = ScopedBlock.new(self)
            else_scope.instance_eval(&else_block)
            stmt :if_else, [cond], { then_scope: then_scope, else_scope: else_scope }
        end
        
        # Memory operations
        def load(addr, width)
            addr = resolve_const(addr)
            stmt :load, [tmpvar(:i32), addr], { width: width }
        end
        
        def store(addr, val, width)
            addr = resolve_const(addr)
            val = resolve_const(val)
            stmt :store, [addr, val], { width: width }
        end
        
        # PC operations (for branches/jumps)
        def set_pc(val)
            val = resolve_const(val)
            stmt :set_pc, [val]
        end
        
        def get_pc
            stmt :get_pc, [tmpvar(:u32)]
        end
        
        # Branch helper (conditional PC update)
        def branch_if(cond, target)
            cond = resolve_const(cond)
            target = resolve_const(target)
            stmt :branch, [cond, target]
        end

        private def tmpvar(type); var("_tmp#{next_counter}".to_sym, type); end
        
        # stmt adds statement into tree and returns operand[0] (result in most cases)
        def stmt(name, operands, attrs = nil)
            @tree << IrStmt.new(name, operands, attrs)
            operands[0]
        end

        # Look up variables from parent scope when not found locally
        def method_missing(name, *args, &block)
            # Check if parent scope has this variable
            if @parent && @parent.vars[name]
                return @parent.vars[name]
            end
            # Try parent's method_missing recursively
            if @parent && @parent.respond_to?(name)
                return @parent.send(name, *args, &block)
            end
            super
        end

        def respond_to_missing?(name, include_private = false)
            (@parent && @parent.vars[name]) || (@parent && @parent.respond_to?(name)) || super
        end
    end
    
    # ScopedBlock - a scope that captures variable assignments and redirects them to its own tree
    # Used for if/else branches to properly capture the operations inside each branch
    class ScopedBlock
        attr_reader :tree, :parent
        
        def initialize(parent)
            @tree = []
            @parent = parent
        end
        
        def stmt(name, operands, attrs = nil)
            @tree << IrStmt.new(name, operands, attrs)
            operands[0]
        end
        
        # Wrap variables from parent to redirect assignments to this scope
        def method_missing(name, *args, &block)
            if @parent.respond_to?(:vars) && @parent.vars[name]
                return ScopedVar.new(self, @parent.vars[name])
            end
            if @parent.respond_to?(name)
                return @parent.send(name, *args, &block)
            end
            super
        end
        
        def respond_to_missing?(name, include_private = false)
            (@parent.respond_to?(:vars) && @parent.vars[name]) || @parent.respond_to?(name) || super
        end
    end
    
    # ScopedVar - wrapper that redirects assignments to the scoped block instead of original scope
    class ScopedVar
        attr_reader :scope, :var
        def initialize(scope, var)
            @scope = scope
            @var = var
        end
        
        def name; @var.name; end
        def type; @var.type; end
        def []=(other); @scope.stmt(:let, [@var, other]); end
        
        # Delegate all other operations to the original var
        def method_missing(name, *args, &block)
            @var.send(name, *args, &block)
        end
        
        def respond_to_missing?(name, include_private = false)
            @var.respond_to?(name) || super
        end
    end
end
