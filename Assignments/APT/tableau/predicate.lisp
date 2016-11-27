
(defun parse-clause (string)
  (let ((predicate-symbol nil)
	(sign 1)
	(ground-terms nil)
	(nonground-terms nil))
    (loop with status = :predicate
       for c across string
       do (if (CHAR/= c #\space)
	      (if (eql status :predicate)
		  (if (char= #\~ c)
		      (setf sign -1)
		      (setf predicate-symbol (* (char-int c) sign) status :opening))
		  (cond ((and (char= c #\() (eql status :opening))
			 (setf status :variable))
			((and (char= c #\space) (eql status :opening))
			 (setf status :ground))
			((and (char= c #\)) (eql status :variable-closing))
			 (setf status :predicate))
			((and (char= c #\space) (eql status :ground-closing))
			 (setf status :predicate))
			;;ground terms
			((and (alpha-char-p c) (char< c #\v) (eql status :variable)) 
			 (push (list predicate-symbol c) ground-terms)
			 (setf status :variable-closing))
			;;predicate with variables
			((and (alpha-char-p c) (char>= c #\v) (eql status :variable))
			 (let ((term (assoc c nonground-terms)))
			   (if (null term)
			       (setf nonground-terms (acons c (list (list predicate-symbol (let ((tmp (gensym)))
											     (setf (symbol-value tmp) nil)
											     tmp)))
							    nonground-terms))
			       (push (list predicate-symbol (cadadr term)) (cdr term))))
			 (setf status :variable-closing))
			((char= c #\space) nil)
			(t (error "syntax-error"))))))
    (if (null ground-terms)
	(loop for x in nonground-terms
	   collect (cdr x))
	(cons ground-terms (loop for x in nonground-terms
			      collect (cdr x))))))

(defun parse-p (file-name)
  (let ((stream (open file-name)))
    (do ((clause (read-line stream nil nil)
		 (read-line stream nil nil))
	 (formula nil))
	((null clause) (close stream) formula)
      (push (parse-clause clause) formula))))

(defun select-branch (tableau)
  (car tableau))

(defun get-unselected-branches (tableau)
  (cdr tableau))

(defun get-value-chain (symbol start)
  "returns nil if sym is an unbounded variable, or the branch where sym sits
is closed under identity substitution. For sym to be a constant or a bounded
variable, returns its value."
  (if (and (not (eql symbol nil)) (symbolp symbol))
      (if (eql (symbol-value symbol) start)
	  ;;We have a cycle, return nil
	  nil
	  (get-value-chain (symbol-value symbol) start))
      symbol))

(defun contradictionp (literal1 literal2)
  (if (= (car literal1) (- (car literal2)))
      (let ((v1 (get-value-chain (cadr literal1) (cadr literal1)))
	    (v2 (get-value-chain (cadr literal2) (cadr literal2))))
	(or (eql v1 v2)
	    (null v1)
	    (null v2)))
      nil))

(defun find-contradiction (atom branch)
  (let ((var1 (cadr atom)))
    (loop for (predicate2 var2) in branch
	 when (contradictionp atom (list predicate2 var2))
	 collect (if (null (get-value-chain var1 var1))
		     ;;var1 is an unbounded variable
		     (if (null (get-value-chain var2 var2))
			 ;;so is var2
			 (list var1 var2)
			 ;;var2 is either constant or bounded to some constant
			 (list var1 (get-value-chain var2 var2)))
		     (if (null (get-value-chain var2 var2))
			 (list (get-value-chain var1 var1) var2)
			 (list (get-value-chain var1 var1)
			       (get-value-chain var2 var2)))))))

(defun generate-pairlist (branch)
  (if (null branch)
      '()
      (append (find-contradiction (car branch) (cdr branch))
	      (generate-pairlist (cdr branch)))))

(defun generate-applicable-formula-list (branch formula-list test-function)
  (loop for formula in formula-list
       when (funcall test-function formula branch)
       collect formula))

(defun rename (nonground-literal-list)
  (let ((new-symbol (gensym)))
    (setf (symbol-value new-symbol) nil)
    (loop 
       for (predicate var) in nonground-literal-list
       collect (if (symbolp var)
		   (list predicate new-symbol)
		   (list predicate var)))))

(defun apply-extension-rule (branch formula)
  (loop for literal-list in formula
     and groundp = t then nil
     nconc (let ((renamed-literal-list (if groundp
					literal-list
					(rename literal-list))))
	     (loop for literal in renamed-literal-list
		collect (nconc (list literal) branch)))))

(defun apply-closure-rule (branch pair)
  (let ((a (car pair))
	(b (cadr pair)))
    (cond
      ;;closure under identity
      ((and (symbolp a) (symbolp b))
       (cond
	 ;;a and b are both unbounded.
	 ((and (null (symbol-value a)) (null (symbol-value b)))
	  (setf (symbol-value a) b
		(symbol-value b) a)
	  (list nil nil))
	 ;;a is unbounded, b is bounded to some other variable.
	 ((null (symbol-value a)) 
	  (setf (symbol-value a) (symbol-value b)
		(symbol-value b) a)
	  (list nil (symbol-value a)))
	 ;;b is unbounded, a is ...
	 ((null (symbol-value b))
	  (setf (symbol-value b) (symbol-value a)
		(symbol-value a) b)
	  (list (symbol-value b) nil))
	 ;;both a and b are bounded
	 (t (let ((backup (list (symbol-value a) (symbol-value b)))
		  (tmp (symbol-value a)))
	      (setf (symbol-value a) (symbol-value b)
		    (symbol-value b) tmp)
	      backup))))
       ((symbolp a) (let ((backup (list (symbol-value a) b)))
		      (setf (symbol-value a) b)
		      backup))
       ((symbolp b) (let ((backup (list a (symbol-value b))))
		      (setf (symbol-value b) a)
		      backup))
       (t nil))))

(defun unapply-closure-rule (branch pair backup)
  (if (null backup)
      nil
      (let ((a (car pair))
	    (b (cadr pair)))
	(if (symbolp a)
	    (setf (symbol-value a) (car backup)))
	(if (symbolp b)
	    (setf (symbol-value b) (cadr backup))))))

(defun close-tableau (tableau)
  (if (null tableau)
      t
      (let* ((current-branch (select-branch tableau))
	     (unselected-branches (get-unselected-branches tableau))
	     (pair-list (generate-pairlist current-branch)))
	(if (null pair-list)
	    nil
	    (loop with backup = nil
	       for pair in pair-list
	       do (progn (setf backup (apply-closure-rule current-branch pair))
			 (if (null (close-tableau unselected-branches))
			     (unapply-closure-rule current-branch pair backup)
			     (return-from close-tableau t))))))))

(defun connection-tableau (formula branch)
  (let ((atom (car branch)))
    (loop for subformula in formula
	 do (loop for atom1 in subformula
		 do (when (contradictionp atom1 atom)
		      (return-from connection-tableau t))
		 finally (return nil)))))

(defun dfs (current-tableau total-tableau depth depth-limit formula-list)
  (if (close-tableau total-tableau)
      t
      (if (or (>= depth depth-limit) (null current-tableau))
	  nil
	  (let* ((current-branch (select-branch current-tableau))
		 (unselected-branches (get-unselected-branches current-tableau))
		 (applicable-formula-list (generate-applicable-formula-list
					   current-branch
					   formula-list
					   #'connection-tableau)))
	    ;;applying extension rule.
	    (if (null applicable-formula-list)
		(dfs unselected-branches total-tableau (1+ depth) depth-limit formula-list)
		(loop with intermediate-result = nil
		   for formula in applicable-formula-list
		   do (progn
			(setf intermediate-result
			      (append unselected-branches
				      (apply-extension-rule current-branch formula)))
			(if (null (dfs intermediate-result intermediate-result (1+ depth) depth-limit
				       formula-list))
			    nil
			    ;;break out the loop and return.
			    (return-from dfs t)))
		   finally (return nil)))))))

(defun initialization (formula)
   (loop with branch = (list (list 0 t))
      for literal-list in formula 
      nconc (let ((renamed-literal-list (rename literal-list)))
	  (loop for literal in renamed-literal-list
	     collect (nconc (list literal) branch) into result
	     finally (return result)))))

(defun proof-predicate (filename)
  (let ((formula-list (parse-p filename)))
    (loop for depth-limit = 1 then (1+ depth-limit)
       do (progn (format t "Current depth limit: ~A~%" depth-limit)
		 (loop for formula in formula-list
		      do (if (dfs (initialization formula)
				  (initialization formula)
				  0 depth-limit
				  formula-list)
			     (return-from proof-predicate t)))))))