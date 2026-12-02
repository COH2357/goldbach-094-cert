#define main original_phase_reference
#include "phase-fixed.cpp"
#undef main

#include <array>
#include <chrono>
#include <stdexcept>

// GNU MP's documented mpz_t layout. Link to the Windows Lean distribution's
// libgmp.a. The limb pointer is opaque to this experiment.
struct MpzRaw { int allocated, used; void* limbs; };
extern "C" {
void __gmpz_init(MpzRaw*);
void __gmpz_clear(MpzRaw*);
void __gmpz_add(MpzRaw*,const MpzRaw*,const MpzRaw*);
void __gmpz_sub(MpzRaw*,const MpzRaw*,const MpzRaw*);
void __gmpz_mul(MpzRaw*,const MpzRaw*,const MpzRaw*);
void __gmpz_mul_si(MpzRaw*,const MpzRaw*,long);
void __gmpz_mul_2exp(MpzRaw*,const MpzRaw*,unsigned long);
void __gmpz_fdiv_q_2exp(MpzRaw*,const MpzRaw*,unsigned long);
void __gmpz_fdiv_r_2exp(MpzRaw*,const MpzRaw*,unsigned long);
void __gmpz_and(MpzRaw*,const MpzRaw*,const MpzRaw*);
int __gmpz_cmp(const MpzRaw*,const MpzRaw*);
void __gmpz_set_ui(MpzRaw*,unsigned long);
void __gmpz_import(MpzRaw*,std::size_t,int,std::size_t,int,std::size_t,const void*);
void* __gmpz_export(void*,std::size_t*,int,std::size_t,int,std::size_t,const MpzRaw*);
std::size_t __gmpz_sizeinbase(const MpzRaw*,int);
char* __gmpz_get_str(char*,int,const MpzRaw*);
}

struct Mpz {
    MpzRaw v{};
    Mpz(){__gmpz_init(&v);}
    ~Mpz(){__gmpz_clear(&v);}
    Mpz(const Mpz&)=delete;
    Mpz& operator=(const Mpz&)=delete;
    MpzRaw* ptr(){return &v;}
    const MpzRaw* ptr() const{return &v;}
};

namespace packet {

using Byte = unsigned char;
using UWide = __uint128_t;
using Clock = std::chrono::steady_clock;
constexpr unsigned digit_bits=104;
constexpr unsigned digit_bytes=digit_bits/8;
constexpr Wide center_bias=Wide{1} << (digit_bits-1);
constexpr Int mesh_bias=64*scale;
constexpr Int chirp_offset=1 << 15;
constexpr Int cyclic_offset=32*scale;
constexpr unsigned chirp_frac=14;
constexpr Int last_allowed_center_nano=1132490LL*1000000000LL-100000;
constexpr std::size_t frozen_prefix=2001050;

double seconds(Clock::time_point t) {
    return std::chrono::duration<double>(Clock::now()-t).count();
}

void ensure(bool b,const char* message) {
    if(!b)throw std::runtime_error(message);
}

void digit_bytes_le(Byte* bytes,UWide x) {
    for(unsigned j=0;j<digit_bytes;++j){
        bytes[j]=static_cast<Byte>(x);
        x>>=8;
    }
}

UWide load_bytes_le(const Byte* bytes) {
    UWide x=0;
    for(unsigned j=digit_bytes;j>0;--j)x=(x<<8)|bytes[j-1];
    return x;
}

void from_bytes(Mpz& p,const std::vector<Byte>& bytes) {
    __gmpz_import(p.ptr(),bytes.size(),-1,1,-1,0,bytes.data());
}

// Converts balanced signed coefficients to base digits via a carry of 0 or -1.
template<typename F>
void signed_packet(Mpz& p,std::size_t len,F coefficient,std::vector<Byte>& bytes) {
    bytes.resize(len*digit_bytes);
    int carry=0;
    for(std::size_t j=0;j<len;++j) {
        const Wide d=coefficient(j)+carry;
        ensure(-center_bias<d && d<center_bias,"signed field overflow");
        carry=d<0 ? -1 : 0;
        digit_bytes_le(&bytes[j*digit_bytes],static_cast<UWide>(d));
    }
    from_bytes(p,bytes);
    if(carry<0) {
        Mpz wrap;
        __gmpz_set_ui(wrap.ptr(),1);
        __gmpz_mul_2exp(wrap.ptr(),wrap.ptr(),digit_bits*len);
        __gmpz_sub(p.ptr(),p.ptr(),wrap.ptr());
    }
}

void uniform(Mpz& p,std::size_t len,UWide field,std::vector<Byte>& bytes) {
    bytes.resize(len*digit_bytes);
    for(std::size_t j=0;j<len;++j)digit_bytes_le(&bytes[j*digit_bytes],field);
    from_bytes(p,bytes);
}

void to_bytes(const Mpz& p,std::size_t len,std::vector<Byte>& bytes) {
    ensure(p.v.used>=0,"negative after guard");
    ensure(__gmpz_sizeinbase(p.ptr(),2) <= digit_bits*len,"export beyond packet");
    bytes.assign(len*digit_bytes,0);
    std::size_t out=0;
    __gmpz_export(bytes.data(),&out,-1,1,-1,0,p.ptr());
    ensure(out<=bytes.size(),"wrong packet length");
}

Wide guarded_coeff(const std::vector<Byte>& bytes,std::size_t j) {
    return static_cast<Wide>(load_bytes_le(&bytes[j*digit_bytes]))-center_bias;
}

Z chirp(unsigned j,unsigned length) {
    const auto residue=(static_cast<std::uint64_t>(j)*j) % (2u*length);
    return cis(round_quot(static_cast<Wide>(residue)*tau,2u*length));
}

struct Setup {
    unsigned power;
    unsigned length;
    Int period_num;
    Int period_den;
    Int dx;
    Int center;
    Int gain;
    int first;
    int last;
};

Setup settings(bool small,bool masked) {
    if(small){
        const unsigned pow=18,len=1u<<pow;
        const Int dx=scale/(2*len);
        const Int center=log_center-log_ten_upper+scale/32;
        const Int gain=fixed_mul(gain_coefficient,fixed_exp(round_quot(center-log_center,2)));
        const int left=-static_cast<int>(scale/(32*dx))-2;
        const int right=static_cast<int>((19*scale/100+dx-1)/dx)+2;
        return {pow,len,1,2,dx,center,gain,left,right};
    }
    const int edge=static_cast<int>((log_ten_upper+step-1)/step)+1;
    return {n_exp,n,6,1,step,log_center,gain_coefficient,-edge,edge};
}

void general_dft(std::vector<Z>& dst,const std::vector<Z>& twiddle,
                 const std::vector<std::uint32_t>& rev) {
    const unsigned len=dst.size();
    if(len==n){positive_dft(dst,twiddle,rev);return;}
    for(unsigned j=0;j<len;++j)if(j<rev[j])std::swap(dst[j],dst[rev[j]]);
    for(unsigned half=1;half<len;half<<=1){
        const auto span=half<<1;
        const auto stride=len/span;
        for(unsigned p=0;p<len;p+=span){
            for(unsigned j=0;j<half;++j){
                const Z a=dst[p+j],b=dst[p+j+half]*twiddle[j*stride];
                dst[p+j]=a+b;
                dst[p+j+half]=a-b;
            }
        }
    }
}

// Multiply n individual unsigned fields with b_i < 2^16 by spreading sixteen
// bitplanes. The result must fit in a field for subsequent extraction.
void hadamard(Mpz& p,const Mpz& a,const Mpz& b,const Mpz& low) {
    Mpz tmp,mask;
    __gmpz_set_ui(mask.ptr(),1);
    __gmpz_mul_2exp(mask.ptr(),mask.ptr(),digit_bits);
    Mpz one;
    __gmpz_set_ui(one.ptr(),1);
    __gmpz_sub(mask.ptr(),mask.ptr(),one.ptr());
    __gmpz_set_ui(p.ptr(),0);
    for(unsigned l=0;l<16;++l){
        __gmpz_fdiv_q_2exp(tmp.ptr(),b.ptr(),l);
        __gmpz_and(tmp.ptr(),tmp.ptr(),low.ptr());
        __gmpz_mul(tmp.ptr(),tmp.ptr(),mask.ptr());
        __gmpz_and(tmp.ptr(),tmp.ptr(),a.ptr());
        __gmpz_mul_2exp(tmp.ptr(),tmp.ptr(),l);
        __gmpz_add(p.ptr(),p.ptr(),tmp.ptr());
    }
}

Wide floor_quot(Wide num,Wide den) {
    return num>=0 ? num/den : -((-num+den-1)/den);
}

void final_masked_chirp(std::vector<Int>& re_out,const std::vector<Z>& conv,
                        const std::vector<Z>& chirp_q14,const Mpz& qcos,const Mpz& qsin,
                        const Mpz& low,const Mpz& mask_after_shift,const Mpz& rounding_guard,
                        std::vector<Byte>& data) {
    const auto len=conv.size();
    Mpz a,b,re,im,work,aux;
    signed_packet(a,len,[&](std::size_t j){
        ensure(std::abs(conv[j].r)<cyclic_offset,"real cyclic digit outside its offset");
        return conv[j].r+cyclic_offset;
    },data);
    signed_packet(b,len,[&](std::size_t j){
        ensure(std::abs(conv[j].i)<cyclic_offset,"imaginary cyclic digit outside its offset");
        return conv[j].i+cyclic_offset;
    },data);
    hadamard(re,a,qcos,low);
    hadamard(im,b,qsin,low);
    __gmpz_sub(work.ptr(),re.ptr(),im.ptr());
    // Expand (r+A)(cos+B)-(i+A)(sin+B).
    __gmpz_sub(aux.ptr(),a.ptr(),b.ptr());
    __gmpz_mul_2exp(aux.ptr(),aux.ptr(),15);
    __gmpz_sub(work.ptr(),work.ptr(),aux.ptr());
    __gmpz_sub(aux.ptr(),qcos.ptr(),qsin.ptr());
    __gmpz_mul_2exp(aux.ptr(),aux.ptr(),53);
    __gmpz_sub(work.ptr(),work.ptr(),aux.ptr());
    __gmpz_add(work.ptr(),work.ptr(),rounding_guard.ptr());
    __gmpz_fdiv_q_2exp(work.ptr(),work.ptr(),chirp_frac);
    __gmpz_and(work.ptr(),work.ptr(),mask_after_shift.ptr());
    to_bytes(work,len,data);
    for(std::size_t j=0;j<len;++j) {
        const Wide v=static_cast<Wide>(load_bytes_le(&data[j*digit_bytes]))-
            (center_bias>>chirp_frac);
        const Wide expect=floor_quot(static_cast<Wide>(conv[j].r)*chirp_q14[j].r-
            static_cast<Wide>(conv[j].i)*chirp_q14[j].i+(Wide{1}<<(chirp_frac-1)),
            Wide{1}<<chirp_frac);
        ensure(v==expect,"packed Q14 chirp differs from exact scalar arithmetic");
        re_out[j]=static_cast<Int>(v);
    }
}

void accumulate(std::vector<Int>& f,int j,const Setup& cfg,Int coeff,Int power) {
    f[j]+=2*fixed_mul(coeff,power);
}

void run_digits(Mpz& dest,const Mpz& src,unsigned start,std::size_t len) {
    __gmpz_fdiv_q_2exp(dest.ptr(),src.ptr(),digit_bits*start);
    __gmpz_fdiv_r_2exp(dest.ptr(),dest.ptr(),digit_bits*len);
}

bool guard_compare(const Mpz& values,const Mpz& mask,const Mpz& cap) {
    Mpz check;
    __gmpz_add(check.ptr(),mask.ptr(),cap.ptr());
    __gmpz_sub(check.ptr(),check.ptr(),values.ptr());
    ensure(check.v.used>=0,"negative guarded comparison");
    __gmpz_and(check.ptr(),check.ptr(),mask.ptr());
    return __gmpz_cmp(check.ptr(),mask.ptr())==0;
}

std::array<bool,3> stencil_checks(const std::vector<Int>& mesh,Int cap,
                                  std::vector<Byte>& bytes) {
    Mpz p,g,c,r1,r2,r3,r4,bl,br,temp;
    const auto len=mesh.size();
    signed_packet(p,len,[&](std::size_t j) {
        ensure(-mesh_bias<=mesh[j] && mesh[j]<mesh_bias,"mesh exceeds positive offset");
        return mesh[j]+mesh_bias;
    },bytes);
    uniform(g,len,center_bias,bytes);
    uniform(c,len,mesh_bias+cap,bytes);
    const bool grid=guard_compare(p,g,c);
    const auto cells=len-3;
    run_digits(r1,p,0,cells);
    run_digits(r2,p,1,cells);
    run_digits(r3,p,2,cells);
    run_digits(r4,p,3,cells);
    __gmpz_mul_si(bl.ptr(),r1.ptr(),-2);
    __gmpz_mul_si(temp.ptr(),r2.ptr(),15);
    __gmpz_add(bl.ptr(),bl.ptr(),temp.ptr());
    __gmpz_mul_si(temp.ptr(),r3.ptr(),6);
    __gmpz_add(bl.ptr(),bl.ptr(),temp.ptr());
    __gmpz_sub(bl.ptr(),bl.ptr(),r4.ptr());
    __gmpz_mul_si(br.ptr(),r4.ptr(),-2);
    __gmpz_mul_si(temp.ptr(),r3.ptr(),15);
    __gmpz_add(br.ptr(),br.ptr(),temp.ptr());
    __gmpz_mul_si(temp.ptr(),r2.ptr(),6);
    __gmpz_add(br.ptr(),br.ptr(),temp.ptr());
    __gmpz_sub(br.ptr(),br.ptr(),r1.ptr());
    uniform(g,cells,center_bias,bytes);
    uniform(c,cells,18*(mesh_bias+cap),bytes);
    return {grid,guard_compare(bl,g,c),guard_compare(br,g,c)};
}

std::array<Int,3> scalar_max(const std::vector<Int>& f) {
    std::array<Int,3> res{*std::max_element(f.begin(),f.end()),
        std::numeric_limits<Int>::min(),std::numeric_limits<Int>::min()};
    for(std::size_t j=0;j+3<f.size();++j) {
        const auto a=f[j],b=f[j+1],c=f[j+2],d=f[j+3];
        res[1]=std::max(res[1],static_cast<Int>(round_quot(-2*a+15*b+6*c-d,18)));
        res[2]=std::max(res[2],static_cast<Int>(round_quot(-a+6*b+15*c-2*d,18)));
    }
    return res;
}

int replay(bool small,bool use_masks) {
    const auto cfg=settings(small,use_masks);
    const unsigned len=cfg.length;
    const std::size_t cells=cfg.last-cfg.first+1;
    const auto begun=Clock::now();
    std::vector<Z> terms;
    std::vector<unsigned> bins;
    std::vector<Int> offsets;
    std::ifstream table("zeros6.txt");
    ensure(bool(table),"missing zeros6.txt");
    Int coeff_l1=0;
    for(std::string row;std::getline(table,row);) {
        const Int nano=read_nanounits(row);
        if(nano>last_allowed_center_nano)break;
        const Int g=(nano+50)/100;
        const auto m=static_cast<unsigned>(round_quot(static_cast<Wide>(g)*cfg.period_num*scale,
            static_cast<Wide>(tau)*cfg.period_den*t_scale));
        ensure(m<len/2,"frequency outside packed mesh");
        const Wide t=round_quot(static_cast<Wide>(g)*scale,t_scale);
        const auto d=static_cast<Int>(t-round_quot(static_cast<Wide>(m)*tau*cfg.period_den,cfg.period_num));
        bins.push_back(m);
        offsets.push_back(d);
        const Z w=coefficient(g);
        coeff_l1+=std::abs(w.r)+std::abs(w.i);
        terms.push_back(w*cis(round_quot(static_cast<Wide>(g)*cfg.center,t_scale)));
    }
    ensure(terms.size()==frozen_prefix,"unexpected number of ordinates in the frozen prefix");
    ensure(coeff_l1<25*scale,"input mass too large");
    std::cout<<"center prep "<<seconds(begun)<<" s; centers "<<terms.size()<<"; N "<<len<<"; mesh "<<cells
        <<"; masks "<<(use_masks?"Q14 packed":"direct Q48")<<std::endl;

    const auto before_chirp=Clock::now();
    std::vector<Z> phases(len),chirp14;
    for(unsigned j=0;j<len;++j)phases[j]=chirp(j,len);
    std::vector<Byte> data;
    Mpz br,bi,guard2,qcos,qsin,low,mask_after_shift,rounding_guard;
    signed_packet(br,len,[&](auto j){return phases[j].r;},data);
    signed_packet(bi,len,[&](auto j){return -phases[j].i;},data);
    uniform(guard2,2ull*len,center_bias,data);
    if(use_masks) {
        chirp14.resize(len);
        for(unsigned j=0;j<len;++j)chirp14[j]={
            static_cast<Int>(round_quot(phases[j].r,Wide{1}<<(48-chirp_frac))),
            static_cast<Int>(round_quot(phases[j].i,Wide{1}<<(48-chirp_frac)))
        };
        signed_packet(qcos,len,[&](auto j){return chirp14[j].r+chirp_offset;},data);
        signed_packet(qsin,len,[&](auto j){return chirp14[j].i+chirp_offset;},data);
        uniform(low,len,1,data);
        uniform(mask_after_shift,len,(UWide{1}<<(digit_bits-chirp_frac))-1,data);
        uniform(rounding_guard,len,center_bias+(Wide{1}<<(chirp_frac-1)),data);
    }
    std::cout<<"chirp+constant packet prep "<<seconds(before_chirp)<<" s"<<std::endl;

    std::vector<Z> twiddle(len/2),dst(len),cyclic(len);
    std::vector<unsigned> rev(len);
    for(unsigned j=0;j<len/2;++j)twiddle[j]=cis(round_quot(static_cast<Wide>(j)*tau,len));
    for(unsigned j=1;j<len;++j)rev[j]=(rev[j>>1]>>1)|((j&1)<<(cfg.power-1));

    std::vector<Int> reference(cells),packed(cells),powers(cells,scale),real_out(len);
    for(int k=0;k<kmax;++k) {
        const auto t0=Clock::now();
        std::fill(dst.begin(),dst.end(),Z{});
        for(std::size_t j=0;j<terms.size();++j) {
            dst[bins[j]]=dst[bins[j]]+terms[j];
            terms[j]=terms[j]*Z{0,static_cast<Int>(round_quot(offsets[j],k+1))};
        }
        for(unsigned j=0;j<len;++j)cyclic[j]=dst[j]*phases[j];
        Mpz ar,ai,ac,bd,im,tmp;
        signed_packet(ar,len,[&](auto j){return cyclic[j].r;},data);
        signed_packet(ai,len,[&](auto j){return cyclic[j].i;},data);
        const auto t1=Clock::now();
        __gmpz_mul(ac.ptr(),ar.ptr(),br.ptr());
        __gmpz_mul(bd.ptr(),ai.ptr(),bi.ptr());
        __gmpz_add(ar.ptr(),ar.ptr(),ai.ptr());
        __gmpz_add(tmp.ptr(),br.ptr(),bi.ptr());
        __gmpz_mul(im.ptr(),ar.ptr(),tmp.ptr());
        __gmpz_sub(im.ptr(),im.ptr(),ac.ptr());
        __gmpz_sub(im.ptr(),im.ptr(),bd.ptr());
        __gmpz_sub(ac.ptr(),ac.ptr(),bd.ptr());
        __gmpz_add(ac.ptr(),ac.ptr(),guard2.ptr());
        __gmpz_add(im.ptr(),im.ptr(),guard2.ptr());
        const auto t2=Clock::now();
        to_bytes(ac,2ull*len,data);
        for(unsigned j=0;j<len;++j)
            cyclic[j].r=static_cast<Int>(round_quot(guarded_coeff(data,j)+guarded_coeff(data,j+len),scale));
        to_bytes(im,2ull*len,data);
        for(unsigned j=0;j<len;++j)
            cyclic[j].i=static_cast<Int>(round_quot(guarded_coeff(data,j)+guarded_coeff(data,j+len),scale));
        if(use_masks)
            final_masked_chirp(real_out,cyclic,chirp14,qcos,qsin,low,mask_after_shift,rounding_guard,data);
        else
            for(unsigned j=0;j<len;++j)real_out[j]=(cyclic[j]*phases[j]).r;
        const auto t3=Clock::now();
        general_dft(dst,twiddle,rev);
        Int moment_error=0;
        for(unsigned j=0;j<len;++j)
            moment_error=std::max(moment_error,std::abs(real_out[j]-dst[j].r));
        for(int q=cfg.first;q<=cfg.last;++q){
            const int index=q-cfg.first;
            const unsigned m=static_cast<unsigned>(q)&(len-1);
            accumulate(reference,index,cfg,dst[m].r,powers[index]);
            accumulate(packed,index,cfg,real_out[m],powers[index]);
            powers[index]=fixed_mul(powers[index],q*cfg.dx);
        }
        std::cout<<"moment "<<k<<" prep "<<std::chrono::duration<double>(t1-t0).count()
            <<" conv "<<std::chrono::duration<double>(t2-t1).count()
            <<" residues+chirp "<<std::chrono::duration<double>(t3-t2).count()
            <<" reference "<<seconds(t3)<<" units_diff "<<moment_error<<std::endl;
    }
    Int max_diff=0;
    for(int q=cfg.first;q<=cfg.last;++q) {
        const int j=q-cfg.first;
        const Int bias=fixed_mul(cfg.gain,fixed_exp(static_cast<Int>(round_quot(q*cfg.dx,2))))
            +static_cast<Int>(round_quot(13*static_cast<Wide>(scale),100));
        reference[j]+=bias;
        packed[j]+=bias;
        max_diff=std::max(max_diff,std::abs(packed[j]-reference[j]));
    }
    const auto ref=scalar_max(reference),p=scalar_max(packed);
    show("reference_grid",ref[0]); show("reference_left",ref[1]); show("reference_right",ref[2]);
    show("packed_grid",p[0]); show("packed_left",p[1]); show("packed_right",p[2]);
    show("max_grid_difference",max_diff);
    ensure(max_diff<scale/1000,"fixed-point difference too large");
    const Int cap=static_cast<Int>(floor_quot(-24*static_cast<Wide>(scale),100));
    const auto t0=Clock::now();
    const auto proof_bits=stencil_checks(packed,cap,data);
    std::cout<<"all guards at -0.24 "<<proof_bits[0]<<" "<<proof_bits[1]<<" "<<proof_bits[2]
        <<"; stencil seconds "<<seconds(t0)<<"; total "<<seconds(begun)<<std::endl;
    return std::all_of(proof_bits.begin(),proof_bits.end(),[](bool x){return x;}) ? 0 : 4;
}

void lean_number(std::ostream& out,const char* name,const Mpz& p,bool zn) {
    std::vector<char> digits((__gmpz_sizeinbase(p.ptr(),2)+3)/4+4);
    __gmpz_get_str(digits.data(),16,p.ptr());
    if(zn) {
        const bool negative=digits[0]=='-';
        out << "def "<<name<<" : Int := "<< (negative?"-":"")<<"((0x"
            <<digits.data()+negative<<" : Nat) : Int)\n";
    } else {
        ensure(p.v.used>=0,"negative natural coefficient");
        out << "def "<<name<<" : Nat := 0x"<<digits.data()<<"\n";
    }
}

// Exercise the kernel on a single moment at the true data centers. This is
// a calibration fixture, not a theorem certifying the supplied zero ordinates.
int emit_moment_fixture(const std::string& name) {
    constexpr unsigned fixture_pow=10,fixture_n=1u<<fixture_pow;
    constexpr Int fixture_period_den=512;
    constexpr Int fixture_center=log_center-log_ten_upper+9*scale/256;
    const auto begun=Clock::now();
    std::vector<Z> a(fixture_n),b(fixture_n),phase(fixture_n),q14(fixture_n);
    std::ifstream table("zeros6.txt");
    ensure(bool(table),"missing zeros6.txt");
    std::size_t count=0;
    for(std::string row;std::getline(table,row);) {
        const Int nano=read_nanounits(row);
        if(nano>last_allowed_center_nano)break;
        const Int g=(nano+50)/100;
        const auto j=static_cast<unsigned>(round_quot(static_cast<Wide>(g)*scale,
            static_cast<Wide>(tau)*t_scale*fixture_period_den));
        ensure(j<fixture_n/2,"fixture frequency overflow");
        a[j]=a[j]+coefficient(g)*cis(round_quot(static_cast<Wide>(g)*fixture_center,t_scale));
        ++count;
    }
    ensure(count==frozen_prefix,"wrong fixture ordinate count");
    for(unsigned j=0;j<fixture_n;++j) {
        phase[j]=chirp(j,fixture_n);
        b[j]={phase[j].r,-phase[j].i};
        a[j]=a[j]*phase[j];
        q14[j]={
            static_cast<Int>(round_quot(phase[j].r,Wide{1}<<(48-chirp_frac))),
            static_cast<Int>(round_quot(phase[j].i,Wide{1}<<(48-chirp_frac)))
        };
    }
    std::vector<Byte> bytes;
    Mpz ar,ai,br,bi,qr,qi,g,rr,ii,work,tmp,expected;
    signed_packet(ar,fixture_n,[&](auto j){return a[j].r;},bytes);
    signed_packet(ai,fixture_n,[&](auto j){return a[j].i;},bytes);
    signed_packet(br,fixture_n,[&](auto j){return b[j].r;},bytes);
    signed_packet(bi,fixture_n,[&](auto j){return b[j].i;},bytes);
    signed_packet(qr,fixture_n,[&](auto j){return q14[j].r+chirp_offset;},bytes);
    signed_packet(qi,fixture_n,[&](auto j){return q14[j].i+chirp_offset;},bytes);
    uniform(g,2*fixture_n,center_bias,bytes);
    __gmpz_mul(rr.ptr(),ar.ptr(),br.ptr());
    __gmpz_mul(tmp.ptr(),ai.ptr(),bi.ptr());
    __gmpz_sub(rr.ptr(),rr.ptr(),tmp.ptr());
    __gmpz_add(rr.ptr(),rr.ptr(),g.ptr());
    __gmpz_mul(ii.ptr(),ar.ptr(),bi.ptr());
    __gmpz_mul(tmp.ptr(),ai.ptr(),br.ptr());
    __gmpz_add(ii.ptr(),ii.ptr(),tmp.ptr());
    __gmpz_add(ii.ptr(),ii.ptr(),g.ptr());
    to_bytes(rr,2*fixture_n,bytes);
    for(unsigned j=0;j<fixture_n;++j)
        a[j].r=static_cast<Int>(floor_quot(guarded_coeff(bytes,j)+guarded_coeff(bytes,j+fixture_n)+scale/2,scale));
    to_bytes(ii,2*fixture_n,bytes);
    for(unsigned j=0;j<fixture_n;++j)
        a[j].i=static_cast<Int>(floor_quot(guarded_coeff(bytes,j)+guarded_coeff(bytes,j+fixture_n)+scale/2,scale));
    signed_packet(expected,fixture_n,[&](std::size_t j){
        const auto out=floor_quot(static_cast<Wide>(a[j].r)*q14[j].r-
             static_cast<Wide>(a[j].i)*q14[j].i+(Wide{1}<<(chirp_frac-1)),Wide{1}<<chirp_frac);
        return out+(center_bias>>chirp_frac);
    },bytes);
    std::ofstream source(name,std::ios::binary);
    ensure(bool(source),"cannot open Lean fixture destination");
    source << R"lean(import PackBench

/-! Numerical calibration fixture. Constants are the actual moment-zero packets
from the frozen 2,001,050 Odlyzko centers on a tiny mesh near the limiting phase.
This proves the arithmetic replay on these packets, independently of C++.
It neither proves the ordinates are zeros nor certifies the remaining mesh. -/
namespace ActualPackedMoment
open MertensPackBench
)lean";
    lean_number(source,"ar",ar,true);
    lean_number(source,"ai",ai,true);
    lean_number(source,"br",br,true);
    lean_number(source,"bi",bi,true);
    lean_number(source,"qr",qr,false);
    lean_number(source,"qi",qi,false);
    lean_number(source,"expected",expected,false);
    source << R"lean(
def low : Nat := repeatPow 1 104 10
def guard2 : Int := (repeatPow (1 <<< 103) 104 11 : Nat)
def wordMask : Nat := (1 <<< (104*1024))-1

def wrapRound (value : Int) : Nat :=
  let positive := (value+guard2).toNat
  let wrap := (positive &&& wordMask) + (positive >>> (104*1024)) - low*(1 <<< 103)
  let near := ((wrap+low*(1 <<< 47)) >>> 48) &&& (low*((1 <<< 56)-1))
  near-low*((1 <<<55)-(1 <<<53))

def checked : Bool :=
  let ac := ar*br
  let bd := ai*bi
  let a := wrapRound (ac-bd)
  let b := wrapRound ((ar+ai)*(br+bi)-ac-bd)
  let re := hadamardPacked 104 16 a qr low
  let im := hadamardPacked 104 16 b qi low
  let value : Int := (re : Int)-(im : Int)-((1 <<< 15 : Nat) : Int)*((a : Int)-(b : Int))-
    ((1 <<<53 : Nat) : Int)*((qr : Int)-(qi : Int))
  let positive := (value + (low*((1 <<<103)+(1 <<<13)) : Nat)).toNat
  ((positive >>>14) &&& (low*((1 <<<90)-1))) == expected

set_option maxHeartbeats 0 in
theorem exact_replay : checked = true := by decide +kernel

#print axioms exact_replay
end ActualPackedMoment
)lean";
    ensure(bool(source),"failed writing fixture");
    std::cout<<"Lean fixture "<<name<<" prepared in "<<seconds(begun)<<" s"<<std::endl;
    return 0;
}

int emit_window_fixture(const std::string& name) {
    constexpr unsigned nPow=11,len=1u<<nPow,extent=466,cells=2*extent+1;
    constexpr Int period_den=512;
    constexpr Int lmid=log_center-log_ten_upper+9*scale/256;
    constexpr Int offset=512*scale;
    const auto started=Clock::now();
    std::ofstream source(name,std::ios::binary);
    ensure(bool(source),"cannot open window fixture");
    source << R"lean(import PackBench

/-! Tiny actual-data calibration. This kernel replay checks ten moments, signed
convolution, per-field Q48 and Q14 rounding, Horner interpolation in the local
logarithm offset, and the mesh and cubic controls. The admitted inputs here
are the literal packed arithmetic coefficients, not a zero-location theorem. -/
namespace ActualPackedWindow
open MertensPackBench
)lean";
    std::vector<Z> terms,phase(len),q14(len),dst(len);
    std::vector<unsigned> bins;
    std::vector<Int> deviations;
    std::ifstream table("zeros6.txt");
    ensure(bool(table),"missing zeros6.txt");
    Wide cubes=0;
    for(std::string row;std::getline(table,row);) {
        const Int nano=read_nanounits(row);
        if(nano>last_allowed_center_nano)break;
        const Int g=(nano+50)/100;
        const Wide up=(g+t_scale-1)/t_scale+1;
        cubes+=up*up*up;
        const auto j=static_cast<unsigned>(round_quot(static_cast<Wide>(g)*scale,
            static_cast<Wide>(tau)*t_scale*period_den));
        ensure(j<len/2,"window fixture frequency overflow");
        bins.push_back(j);
        deviations.push_back(static_cast<Int>(round_quot(static_cast<Wide>(g)*scale,
            t_scale*period_den)-static_cast<Wide>(j)*tau));
        terms.push_back(coefficient(g)*cis(round_quot(static_cast<Wide>(g)*lmid,t_scale)));
    }
    ensure(terms.size()==frozen_prefix,"wrong window fixture ordinate count");
    for(unsigned j=0;j<len;++j) {
        phase[j]=chirp(j,len);
        q14[j]={
            static_cast<Int>(round_quot(phase[j].r,Wide{1}<<(48-chirp_frac))),
            static_cast<Int>(round_quot(phase[j].i,Wide{1}<<(48-chirp_frac)))
        };
    }
    std::vector<Byte> bytes;
    Mpz br,bi,qr,qi,g,expected;
    signed_packet(br,len,[&](auto j){return phase[j].r;},bytes);
    signed_packet(bi,len,[&](auto j){return -phase[j].i;},bytes);
    signed_packet(qr,len,[&](auto j){return q14[j].r+chirp_offset;},bytes);
    signed_packet(qi,len,[&](auto j){return q14[j].i+chirp_offset;},bytes);
    uniform(g,2*len,center_bias,bytes);
    lean_number(source,"br",br,true);
    lean_number(source,"bi",bi,true);
    lean_number(source,"qr",qr,false);
    lean_number(source,"qi",qi,false);

    std::array<std::vector<Int>,kmax> value;
    for(int k=0;k<kmax;++k) {
        std::fill(dst.begin(),dst.end(),Z{});
        for(std::size_t j=0;j<terms.size();++j) {
            dst[bins[j]]=dst[bins[j]]+terms[j];
            terms[j]=terms[j]*Z{0,static_cast<Int>(round_quot(deviations[j],k+1))};
        }
        for(unsigned j=0;j<len;++j)dst[j]=dst[j]*phase[j];
        Int l1=0;
        for(auto p:dst)l1+=std::abs(p.r)+std::abs(p.i);
        ensure(l1<126*scale,"raw signed convolution fixture guard too small");
        Mpz ar,ai,ac,bd,rr,ii,tmp;
        signed_packet(ar,len,[&](auto j){return dst[j].r;},bytes);
        signed_packet(ai,len,[&](auto j){return dst[j].i;},bytes);
        lean_number(source,("ar"+std::to_string(k)).c_str(),ar,true);
        lean_number(source,("ai"+std::to_string(k)).c_str(),ai,true);
        __gmpz_mul(ac.ptr(),ar.ptr(),br.ptr());
        __gmpz_mul(bd.ptr(),ai.ptr(),bi.ptr());
        __gmpz_sub(rr.ptr(),ac.ptr(),bd.ptr());
        __gmpz_add(rr.ptr(),rr.ptr(),g.ptr());
        __gmpz_mul(ac.ptr(),ar.ptr(),bi.ptr());
        __gmpz_mul(bd.ptr(),ai.ptr(),br.ptr());
        __gmpz_add(ii.ptr(),ac.ptr(),bd.ptr());
        __gmpz_add(ii.ptr(),ii.ptr(),g.ptr());
        to_bytes(rr,2*len,bytes);
        for(unsigned j=0;j<len;++j)
            dst[j].r=static_cast<Int>(floor_quot(guarded_coeff(bytes,j)+guarded_coeff(bytes,j+len)+scale/2,scale));
        to_bytes(ii,2*len,bytes);
        value[k].resize(len);
        for(unsigned z=0;z<len;++z) {
            const auto im=floor_quot(guarded_coeff(bytes,z)+guarded_coeff(bytes,z+len)+scale/2,scale);
            value[k][z]=static_cast<Int>(floor_quot(
                static_cast<Wide>(dst[z].r)*q14[z].r-im*q14[z].i+(Wide{1}<<(chirp_frac-1)),
                Wide{1}<<chirp_frac));
        }
        Mpz out;
        signed_packet(out,len,[&](auto z){return value[k][z]+offset;},bytes);
        lean_number(source,("out"+std::to_string(k)).c_str(),out,false);
    }
    std::vector<Int> mesh(cells);
    for(int j=-static_cast<int>(extent);j<=static_cast<int>(extent);++j) {
        Wide v=0;
        const auto z=static_cast<unsigned>(j)&(len-1);
        for(int k=kmax-1;k>=0;--k)
            v=value[k][z]+floor_quot(v*j+len/2,len);
        mesh[j+extent]=static_cast<Int>(2*v);
    }
    signed_packet(expected,cells,[&](auto j){return mesh[j]+offset;},bytes);
    lean_number(source,"expected",expected,false);
    source << R"lean(
def moments : Array (Int × Int) := #[
  (ar9,ai9), (ar8,ai8), (ar7,ai7), (ar6,ai6), (ar5,ai5),
  (ar4,ai4), (ar3,ai3), (ar2,ai2), (ar1,ai1), (ar0,ai0)]

def low : Nat := repeatPow 1 104 11
def guard2 : Int := (repeatPow (1 <<< 103) 104 12 : Nat)
def wordMask : Nat := (1 <<< (104*2048))-1
def off : Nat := 1 <<< 57
def phaseCap : Int := 188588234396139  -- floor(0.67 * 2^48)

def wrapRound (value : Int) : Nat :=
  let positive := (value+guard2).toNat
  let wrap := (positive &&& wordMask) + (positive >>> (104*2048)) - low*(1 <<< 103)
  let near := ((wrap+low*(1 <<< 47)) >>> 48) &&& (low*((1 <<< 56)-1))
  near+low*(off-(1 <<<55))

def roundCentered (value : Int) (shift : Nat) : Nat :=
  let positive := (value + (low*((1 <<<103)+(1 <<<(shift-1))) : Nat)).toNat
  let near := (positive >>> shift) &&& (low*((1 <<<(104-shift))-1))
  near-low*((1 <<<(103-shift))-off)

def moment (ar ai : Int) : Nat :=
  let ac := ar*br
  let bd := ai*bi
  let a := wrapRound (ac-bd)
  let b := wrapRound ((ar+ai)*(br+bi)-ac-bd)
  let re := hadamardPacked 104 16 a qr low
  let im := hadamardPacked 104 16 b qi low
  let value : Int := (re : Int)-(im : Int)-(32768 : Int)*((a : Int)-(b : Int))-
    (off : Int)*((qr : Int)-(qi : Int))
  roundCentered value 14

def indexPacket : Nat → Nat
  | 0 => 0
  | k+1 =>
    let half := 2^k
    let a := indexPacket k
    a + ((a+half*repeatPow 1 104 k) <<< (104*half))

def gridPack : Nat := indexPacket 11 + 2048*repeatPow 1 104 10

def gridMul (q : Nat) : Nat :=
  let mul := hadamardPacked 104 12 q gridPack low
  let product : Int := (mul : Int)-2048*(q : Int)-(off : Int)*(gridPack : Int)+
    (2048*off*low : Nat)
  roundCentered product 11

def allFields (ys : Array Nat) : Nat :=
  2*ys.foldl (fun y stage => stage + gridMul y - off*low) (off*low) - off*low

def windowOf (p : Nat) : Nat :=
  (p >>> (104*(2048-466))) + ((p &&& ((1 <<< (104*467))-1)) <<< (104*466))

def phaseWindow : Nat := windowOf (allFields (moments.map (fun (a,b) => moment a b)))

def fieldCount : Nat := 933

def cutFields (p : Nat) (start width : Nat) : Int :=
  ((p >>> (104*start)) &&& ((1 <<< (104*width))-1) : Nat)

def guard (count : Nat) : Int :=
  (((1 <<< (104*count))-1) / ((1 <<<104)-1) : Nat)

def capCheck (value : Int) (count : Nat) (cap : Int) : Bool :=
  let mask : Int := guard count * (1 <<<103 : Nat)
  let test := (mask+guard count*cap-value).toNat
  test &&& mask.toNat == mask.toNat

def checks (p : Nat) : Bool :=
  let m := fieldCount-3
  let a := cutFields p 0 m
  let b := cutFields p 1 m
  let c := cutFields p 2 m
  let d := cutFields p 3 m
  let cap : Int := (off : Int)+phaseCap
  capCheck p fieldCount cap &&
    capCheck (-2*a+15*b+6*c-d) m (18*cap) &&
    capCheck (-a+6*b+15*c-2*d) m (18*cap)

)lean";
    for(int k=0;k<kmax;++k)
        source<<"set_option maxHeartbeats 0 in\n"
          <<"theorem step"<<k<<" : moment ar"<<k<<" ai"<<k<<" = out"<<k<<" := by decide +kernel\n";
    source << R"lean(
def checkedMoments : Array Nat := #[out9,out8,out7,out6,out5,out4,out3,out2,out1,out0]

theorem moments_exact : moments.map (fun (a,b) => moment a b) = checkedMoments := by
  simp [moments, checkedMoments, step0,step1,step2,step3,step4,step5,step6,step7,step8,step9]

set_option maxHeartbeats 0 in
theorem replay_packed_fields : windowOf (allFields checkedMoments) = expected := by decide +kernel

theorem exact_replay : phaseWindow = expected := by
  unfold phaseWindow
  rw [moments_exact]
  exact replay_packed_fields

theorem limits_checked : checks phaseWindow = true := by
  rw [exact_replay]
  decide +kernel

#print axioms exact_replay
#print axioms limits_checked
end ActualPackedWindow
)lean";
    const auto maxima=scalar_max(mesh);
    show("fixture_grid",maxima[0]); show("fixture_left",maxima[1]); show("fixture_right",maxima[2]);
    const auto scaled_d4=static_cast<long double>(2*cubes)/static_cast<long double>(UWide{1}<<80);
    std::cout<<"fixture normalized derivative_4 crude upper "<<scaled_d4<<"\n";
    std::cout<<"Lean window fixture "<<name<<" prepared in "<<seconds(started)<<" s"<<std::endl;
    return 0;
}

} // namespace packet

int main(int argc,char** argv){
    try {
        if(argc>=3 && std::string(argv[1])=="emit-window")
            return packet::emit_window_fixture(argv[2]);
        if(argc>=3 && std::string(argv[1])=="emit")
            return packet::emit_moment_fixture(argv[2]);
        const bool small=argc<2 || std::string(argv[1])!="full";
        const bool use_masks=argc>=3 && std::string(argv[2])=="masked";
        return packet::replay(small,use_masks);
    } catch (const std::exception& e) {
        std::cerr<<e.what()<<"\n";
        return 2;
    }
}
